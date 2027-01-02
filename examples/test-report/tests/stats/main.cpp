import report.stats;

int main() {
    report::Stats stats{20};
    if (stats.is_slow(19) || !stats.is_slow(20)) return 1;
    stats.record(true, 19);
    stats.record(false, 20);
    stats.record(true, 25);
    if (stats.passed != 2 || stats.failed != 1 || stats.slow != 2 || stats.total_ms != 64) return 2;
    stats.record(true, 4294967295u);
    return stats.total_ms == 4294967359ULL ? 0 : 3;
}
