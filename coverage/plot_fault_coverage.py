from pathlib import Path
import csv
import matplotlib.pyplot as plt

# All files are read from the same directory as this script.
ROOT = Path(__file__).resolve().parent
OUT = ROOT / 'report_plots'
OUT.mkdir(exist_ok=True)

CIRCUITS = {
    'S27': 's27_coverage.csv',
    'S298f_2': 's298f_2_coverage.csv',
    'S344f_2': 's344f_2_coverage.csv',
    'S349f_2': 's349f_2_coverage.csv',
}


def read_coverage(filename):
    path = ROOT / filename
    if not path.is_file():
        raise FileNotFoundError(f'Missing {path}. Check the spelling of the CSV filename.')
    with path.open(newline='', encoding='utf-8-sig') as f:
        reader = csv.DictReader(f)
        required = {'test_count', 'detected_faults', 'total_faults', 'coverage_percent'}
        if not reader.fieldnames or not required.issubset(set(reader.fieldnames)):
            raise ValueError(f'{filename} must contain columns: {", ".join(sorted(required))}')
        rows = list(reader)
    if not rows:
        raise ValueError(f'{filename} contains no test data')
    data = [
        (int(r['test_count']), int(r['detected_faults']),
         int(r['total_faults']), float(r['coverage_percent']))
        for r in rows
    ]
    return data


def first_above(data, threshold):
    return next((n for n, _, _, p in data if p > threshold), None)


def setup_plot(ax, title):
    ax.set(title=title, xlabel='Number of random test vectors', ylabel='Cumulative fault coverage (%)')
    ax.set_ylim(0, 102)
    ax.axhline(75, linestyle='--', linewidth=1, color='gray', label='75% threshold')
    ax.axhline(90, linestyle=':', linewidth=1.5, color='black', label='90% threshold')
    ax.grid(alpha=0.25)


def main():
    results = {}
    for name, filename in CIRCUITS.items():
        data = read_coverage(filename)
        results[name] = data
        x = [r[0] for r in data]
        y = [r[3] for r in data]
        fig, ax = plt.subplots(figsize=(8, 5))
        setup_plot(ax, f'{name}: Random-vector fault coverage')
        ax.plot(x, y, label=name, linewidth=2)
        for threshold in (75, 90):
            n = first_above(data, threshold)
            if n is not None:
                p = next(r[3] for r in data if r[0] == n)
                ax.scatter([n], [p], s=42, zorder=4)
                ax.annotate(f'>{threshold}% at {n}', xy=(n, p), xytext=(8, 9 if threshold == 75 else -16), textcoords='offset points', fontsize=9)
        ax.legend(loc='lower right')
        fig.tight_layout()
        fig.savefig(OUT / f'{name.lower()}_coverage.png', dpi=250)
        fig.savefig(OUT / f'{name.lower()}_coverage.pdf')
        plt.close(fig)

    # Combined full-range comparison
    fig, ax = plt.subplots(figsize=(9, 5.5))
    setup_plot(ax, 'Fault coverage comparison across four benchmark circuits')
    for name, data in results.items():
        ax.plot([r[0] for r in data], [r[3] for r in data], linewidth=1.8, label=name)
    ax.legend(loc='lower right')
    fig.tight_layout()
    fig.savefig(OUT / 'all_circuits_comparison.png', dpi=250)
    fig.savefig(OUT / 'all_circuits_comparison.pdf')
    plt.close(fig)

    # Zoomed-in view is often more useful for comparing early coverage growth.
    fig, ax = plt.subplots(figsize=(9, 5.5))
    setup_plot(ax, 'Early fault coverage comparison (first 100 vectors)')
    for name, data in results.items():
        early = [r for r in data if r[0] <= 100]
        ax.plot([r[0] for r in early], [r[3] for r in early], linewidth=1.8, label=name)
    ax.set_xlim(0, 100)
    ax.legend(loc='lower right')
    fig.tight_layout()
    fig.savefig(OUT / 'first_100_vectors.png', dpi=250)
    fig.savefig(OUT / 'first_100_vectors.pdf')
    plt.close(fig)

    summary = OUT / 'fault_coverage_summary.csv'
    with summary.open('w', newline='', encoding='utf-8') as f:
        writer = csv.writer(f)
        writer.writerow(['circuit', 'random_vectors_applied', 'total_faults', 'detected_faults', 'final_coverage_percent', 'first_above_75', 'first_above_90'])
        for name, data in results.items():
            last = data[-1]
            writer.writerow([name, last[0], last[2], last[1], f'{last[3]:.4f}', first_above(data, 75) or 'Not reached', first_above(data, 90) or 'Not reached'])
            print(f'{name:9} : final {last[3]:7.3f}% ({last[1]}/{last[2]}), >75% at {first_above(data,75)}, >90% at {first_above(data,90)}')
    print(f'\nSaved 6 charts (PNG + PDF) and summary CSV in: {OUT}')


if __name__ == '__main__':
    main()
