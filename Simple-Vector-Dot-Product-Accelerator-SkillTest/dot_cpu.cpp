#include "dot_mac.hpp"
#include <array>
#include <cinttypes>
#include <vp/signal.hpp>

class DotCpu : public IssWrapper
{
public:
    explicit DotCpu(vp::ComponentConf &config)
        : IssWrapper(config), writeback_event(this, writeback)
    {
        traces.new_trace("mac_timing", &mac_trace, vp::DEBUG);
    }

    void reset(bool active) override
    {
        IssWrapper::reset(active);
        if (active)
        {
            pipeline = {};
            sequence = 0;
            issue_wave.set(0);
            commit_wave.set(0);
        }
    }

    void issue(unsigned rd, iss_reg_t value, iss_reg_t pc)
    {
        const int64_t cycle = clock.get_cycles();
        auto &entry = pipeline[cycle % pipeline.size()];
        entry = {cycle + 2, ++sequence, rd, value};
        if (rd != ISS_NB_REGS)
        {
            iss.regfile.scoreboard_reg_invalidate(rd);
        }
        issue_wave.set(sequence);
        mac_trace.msg("ISSUE %u pc=%" PRIx64 "\n", sequence, pc);
        writeback_event.enable();
    }

private:
    struct Writeback
    {
        int64_t cycle = -1;
        uint32_t id = 0;
        unsigned rd = 0;
        iss_reg_t value = 0;
    };

    static void writeback(vp::Block *block, vp::ClockEvent *)
    {
        auto &cpu = *static_cast<DotCpu *>(block);
        const int64_t cycle = cpu.clock.get_cycles();
        auto &entry = cpu.pipeline[cycle % cpu.pipeline.size()];
        if (entry.cycle == cycle)
        {
            if (entry.rd != ISS_NB_REGS)
            {
                cpu.iss.regfile.set_reg(entry.rd, entry.value);
                cpu.iss.regfile.scoreboard_reg_set_timestamp(entry.rd, 0, -1);
            }
            cpu.commit_wave.set(entry.id);
            cpu.value_wave.set(entry.value);
            cpu.mac_trace.msg("WRITEBACK %u value=%016" PRIx64 "\n", entry.id, entry.value);
            entry.cycle = -1;
        }
        if (cpu.pipeline[0].cycle == -1 && cpu.pipeline[1].cycle == -1)
        {
            cpu.writeback_event.disable();
        }
    }

    // The clock engine prepends newly enabled permanent callbacks, so
    // writeback runs before the ISS checks dependencies at the same edge.
    vp::ClockEvent writeback_event;
    std::array<Writeback, 2> pipeline{};
    uint32_t sequence = 0;
    vp::Trace mac_trace;
    vp::Signal<uint32_t> issue_wave{*this, "mac_issue", 32};
    vp::Signal<uint32_t> commit_wave{*this, "mac_writeback", 32};
    vp::Signal<uint64_t> value_wave{*this, "mac_value", 64};
};

iss_reg_t mac_exec(Iss *iss, iss_insn_t *insn, iss_reg_t pc)
{
    // old rd is a decoded, implicit input, so the issue scoreboard also
    // stalls dependent MACs when their accumulator is still in flight.
    const iss_reg_t result = REG_GET(2) + REG_GET(0) * REG_GET(1);
    static_cast<DotCpu &>(iss->top).issue(REG_OUT(0), result, pc);
    return pc + 4;
}

extern "C" vp::Component *gv_new(vp::ComponentConf &config)
{
    return new DotCpu(config);
}
