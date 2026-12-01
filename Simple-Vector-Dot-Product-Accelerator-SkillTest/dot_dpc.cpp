#include <array>
#include <cinttypes>
#include <cstring>
#include <vp/vp.hpp>
#include <vp/itf/io.hpp>
#include <vp/signal.hpp>

class DotDpc : public vp::Component
{
public:
    explicit DotDpc(vp::ComponentConf &config);
    void reset(bool active) override;
    void stop() override { trace.msg("SIM_END\n"); }

private:
    enum State : uint32_t { Idle, Busy, Done };
    static constexpr uint32_t Control = 0x80, Status = 0x84, Result = 0x88;
    static constexpr unsigned Length = 16;

    static vp::IoReqStatus request(vp::Block *block, vp::IoReq *req);
    static void respond(vp::Block *block, vp::TimeEvent *);
    static void tick(vp::Block *block, vp::ClockEvent *);
    void set_state(State next);

    vp::IoSlave input;
    vp::TimeEvent response_event;
    vp::ClockEvent compute_event;
    vp::IoReq *pending = nullptr;
    std::array<uint32_t, 2 * Length> vectors{};
    State state = Idle;
    unsigned index = 0;
    uint32_t accumulator = 0;
    bool started = false;
    uint32_t sequence = 0;

    vp::Trace trace;
    vp::Signal<uint32_t> state_wave{*this, "state", 2};
    vp::Signal<uint32_t> acc_wave{*this, "accumulator", 32};
    vp::Signal<uint32_t> count_wave{*this, "mac_count", 5};
    vp::Signal<uint32_t> computation_wave{*this, "computing", 1};
    vp::Signal<uint32_t> issue_wave{*this, "mmio_issue", 32};
    vp::Signal<uint32_t> response_wave{*this, "mmio_response", 32};
    vp::Signal<uint32_t> offset_wave{*this, "mmio_offset", 12};
    vp::Signal<uint32_t> write_wave{*this, "mmio_write", 1};
    vp::Signal<uint32_t> data_wave{*this, "mmio_data", 32};

    vp::PowerSource leakage, compute, access;
};

DotDpc::DotDpc(vp::ComponentConf &config)
    : vp::Component(config), response_event(this, respond), compute_event(this, tick)
{
    input.set_req_meth(request);
    new_slave_port("input", &input);
    traces.new_trace("trace", &trace, vp::DEBUG);
    power.new_power_source("leakage", &leakage, get_js_config()->get("leakage"));
    power.new_power_source("compute", &compute, get_js_config()->get("compute"));
    power.new_power_source("access", &access, get_js_config()->get("access"));
    leakage.leakage_power_start();
}

void DotDpc::reset(bool active)
{
    if (active)
    {
        pending = nullptr;
        vectors.fill(0);
        index = accumulator = sequence = 0;
        started = false;
        compute.dynamic_power_stop();
        set_state(Idle);
        acc_wave.set(0);
        count_wave.set(0);
        computation_wave.set(0);
        issue_wave.set(0);
        response_wave.set(0);
    }
}

void DotDpc::set_state(State next)
{
    state = next;
    state_wave.set(next);
    trace.msg("STATE %u\n", static_cast<unsigned>(next));
}

vp::IoReqStatus DotDpc::request(vp::Block *block, vp::IoReq *req)
{
    auto &dpc = *static_cast<DotDpc *>(block);
    const auto offset = req->get_addr();
    const bool write = req->get_is_write();
    const bool valid = write ? offset <= Control : offset == Status || offset == Result;
    if (dpc.pending || req->get_size() != 4 || offset % 4 || !valid)
    {
        return vp::IO_REQ_INVALID;
    }
    dpc.pending = req;
    dpc.issue_wave.set(++dpc.sequence);
    dpc.offset_wave.set(offset);
    dpc.write_wave.set(write);
    dpc.trace.msg("REQ %u offset=%" PRIx64 " write=%d\n", dpc.sequence, offset, write);
    // A transport delay in simulated time guarantees five full DPC periods
    // for requests arriving on either phase of the faster CPU clock.
    dpc.response_event.enqueue(5 * dpc.clock.get_period());
    return vp::IO_REQ_PENDING;
}

void DotDpc::respond(vp::Block *block, vp::TimeEvent *)
{
    auto &dpc = *static_cast<DotDpc *>(block);
    auto *req = dpc.pending;
    dpc.pending = nullptr;
    const auto offset = req->get_addr();
    uint32_t value;
    if (req->get_is_write())
    {
        std::memcpy(&value, req->get_data(), sizeof(value));
        if (dpc.state != Busy)
        {
            if (offset < Control)
            {
                dpc.vectors[offset / 4] = value;
            }
            else if (value == 1)
            {
                dpc.started = false;
                dpc.index = dpc.accumulator = 0;
                dpc.acc_wave.set(0);
                dpc.count_wave.set(0);
                dpc.set_state(Busy);
                dpc.compute_event.enqueue(1);
            }
            else if (value == 0)
            {
                dpc.set_state(Idle);
            }
        }
    }
    else
    {
        value = offset == Status ? static_cast<uint32_t>(dpc.state) :
            (dpc.state == Done ? dpc.accumulator : 0);
        std::memcpy(req->get_data(), &value, sizeof(value));
    }
    dpc.access.account_energy_quantum();
    dpc.data_wave.set(value);
    dpc.response_wave.set(dpc.sequence);
    dpc.trace.msg("RESP %u data=%" PRIu32 "\n", dpc.sequence, value);
    req->get_resp_port()->resp(req);
}

void DotDpc::tick(vp::Block *block, vp::ClockEvent *)
{
    auto &dpc = *static_cast<DotDpc *>(block);
    if (!dpc.started)
    {
        dpc.started = true;
        dpc.computation_wave.set(1);
        dpc.compute.dynamic_power_start();
        dpc.trace.msg("COMPUTE_START\n");
        dpc.compute_event.enqueue(1);
        return;
    }

    // Unsigned 32-bit arithmetic reduces both operations modulo 2^32.
    dpc.accumulator += dpc.vectors[dpc.index] * dpc.vectors[Length + dpc.index];
    ++dpc.index;
    dpc.acc_wave.set(dpc.accumulator);
    dpc.count_wave.set(dpc.index);
    dpc.trace.msg("MAC %u acc=%" PRIu32 "\n", dpc.index, dpc.accumulator);
    if (dpc.index == Length)
    {
        dpc.compute.dynamic_power_stop();
        dpc.computation_wave.set(0);
        dpc.trace.msg("COMPUTE_DONE\n");
        dpc.set_state(Done);
    }
    else
    {
        dpc.compute_event.enqueue(1);
    }
}

extern "C" vp::Component *gv_new(vp::ComponentConf &config)
{
    return new DotDpc(config);
}
