export module report.stats;

export namespace report {

struct Stats {
    unsigned slow_ms;
    unsigned long long passed = 0;
    unsigned long long failed = 0;
    unsigned long long slow = 0;
    unsigned long long total_ms = 0;

    bool is_slow(unsigned ms) const { return ms >= slow_ms; }

    void record(bool ok, unsigned ms) {
        if (ok) ++passed;
        else ++failed;
        if (is_slow(ms)) ++slow;
        total_ms += ms;
    }
};

} // namespace report
