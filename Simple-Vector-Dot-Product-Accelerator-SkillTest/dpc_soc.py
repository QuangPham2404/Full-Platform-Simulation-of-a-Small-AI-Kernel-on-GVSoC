"""Timed RV64 system with a project-local custom-0 ISA subset."""

from cpu.iss.isa_gen.isa_gen import InReg, Instr, IsaSubset, OutReg, Range
from cpu.iss.isa_gen.isa_riscv_gen import RiscvIsa
from cpu.iss.riscv import ExecInOrder, RiscvCommon
from pathlib import Path

from gvrun.parameter import TargetParameter
from gvsoc.runner import Target as GvsocTarget
from gvsoc.systree import Component, SlaveItf
from interco.router import Router
from memory.memory import Memory
from utils.loader.loader import ElfLoader
from vp.clock_domain import Clock_domain


def power_table(unit, value):
    return {"type": "linear", "unit": unit,
            "values": {"25": {"1.2": {"any": value}}}}


class DotSoc(Component):
    def __init__(self, parent, name=None):
        super().__init__(parent, name)
        binary = TargetParameter(self, name="binary", value=None,
                                 description="Executable ELF").get_value()
        operands = [OutReg(0, Range(7, 5)), InReg(0, Range(15, 5)),
                    InReg(1, Range(20, 5)), InReg(2, Range(7, 5), dumpName=False)]
        extension = IsaSubset("xdotmac", [
            Instr("mac", operands, "0101010 ----- ----- 000 ----- 0001011")
        ])
        isa = RiscvIsa("rv64_dot", "rv64im", inc_supervisor=False,
                       extensions=[extension])
        isa.add_include('"dot_mac.hpp"')
        cpu = RiscvCommon(self, "cpu", isa=isa, misa=isa.misa, timed=True,
                          binaries=[binary] if binary else [], scoreboard=True,
                          riscv_exceptions=True, prefetcher_size=64,
                          wrapper="dot_cpu.cpp",
                          modules=[ExecInOrder(scoreboard=True)],
                          cflags=["-DCONFIG_ISS_CORE=riscv",
                                  f"-I{Path(__file__).resolve().parent}"],
                          power_models={
                              "insn": {"dynamic": power_table("pJ", 10)},
                              "background": {"leakage": power_table("W", 0.0002)},
                          })
        bus = Router(self, "bus")
        ram = Memory(self, "ram", size=0x100000)
        accelerator = Component(self, "dpc")
        accelerator.add_sources(["dot_dpc.cpp"])
        accelerator.add_properties({
            "leakage": {"leakage": power_table("W", 0.00005)},
            "compute": {"dynamic": power_table("W", 0.001)},
            "access": {"dynamic": power_table("pJ", 4)},
        })
        loader = ElfLoader(self, "loader", binary=binary)
        cpu_clock = Clock_domain(self, "cpu_clock", frequency=100_000_000)
        dpc_clock = Clock_domain(self, "dpc_clock", frequency=50_000_000)
        for component in (cpu, bus, ram, loader):
            cpu_clock.o_CLOCK(component.i_CLOCK())
        dpc_clock.o_CLOCK(accelerator.i_CLOCK())
        bus.o_MAP(ram.i_INPUT(), "ram", base=0, size=0x100000, rm_base=True)
        bus.o_MAP(SlaveItf(accelerator, "input", signature="io"), "dpc",
                  base=0x20000000, size=0x1000, rm_base=True)
        cpu.o_FETCH(bus.i_INPUT())
        cpu.o_DATA(bus.i_INPUT())
        cpu.o_DATA_DEBUG(bus.i_INPUT())
        loader.o_OUT(bus.i_INPUT())
        loader.o_START(cpu.i_FETCHEN())
        loader.o_ENTRY(cpu.i_ENTRY())


class Target(GvsocTarget):
    name = "dot"
    description = "RV64 vector dot-product simulation"
    model = DotSoc
