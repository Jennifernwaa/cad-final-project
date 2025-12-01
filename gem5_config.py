# gem5_config.py
# Compile with: build/X86/gem5.opt gem5_config.py --cmd=workloads/matrix --l2_policy=LRU
# Single-file gem5 configuration script used for cache replacement policy comparisons.

import m5
from m5.objects import *
import argparse
import sys

# Parse Command Line Arguments
parser = argparse.ArgumentParser()
parser.add_argument('--cmd', type=str, required=True,
                    help="Path to the binary to run (e.g., workloads/matrix)")
parser.add_argument('--l2_policy', type=str, choices=['LRU', 'FIFO', 'Random', 'RRIP'],
                    required=True, help="Replacement policy for L2 cache")
args = parser.parse_args()

# Define Cache Classes

# Base class for L1 caches used for both instruction and data caches.
# Configures timing and structural parameters according to project specifications.
class L1Cache(Cache):
    # Set associativity to 8-way.
    assoc = 8
    # Tag access latency in cycles.
    tag_latency = 2
    # Data access latency in cycles.
    data_latency = 2
    # Response latency in cycles.
    response_latency = 2
    # Number of Miss Status Handling Registers for tracking outstanding misses.
    mshrs = 4
    # Number of targets per MSHR for handling multiple requests to same block.
    tgts_per_mshr = 20
    # Total cache size.
    size = '32kB'

    # Initialize the L1 cache with base Cache class initialization.
    def __init__(self, **kwargs):
        super(L1Cache, self).__init__(**kwargs)

# Unified L2 cache class with configurable replacement policy.
# Larger and slower than L1 to reflect memory hierarchy.
class L2Cache(Cache):
    # Set associativity to 16-way.
    assoc = 16
    # Tag access latency in cycles.
    tag_latency = 20
    # Data access latency in cycles.
    data_latency = 20
    # Response latency in cycles.
    response_latency = 20
    # Number of Miss Status Handling Registers for tracking outstanding misses.
    mshrs = 20
    # Number of targets per MSHR for handling multiple requests to same block.
    tgts_per_mshr = 12
    # Total cache size.
    size = '256kB'
    
    # Initialize the L2 cache and set the replacement policy based on command line argument.
    def __init__(self, policy_type, **kwargs):
        super(L2Cache, self).__init__(**kwargs)
        # Select replacement policy based on policy_type argument.
        if policy_type == 'LRU':
            self.replacement_policy = LRURP()
        elif policy_type == 'FIFO':
            self.replacement_policy = FIFORP()
        elif policy_type == 'Random':
            self.replacement_policy = RandomRP()
        elif policy_type == 'RRIP':
            self.replacement_policy = RRIPRP()
        else:
            # Report error and exit if unknown policy is specified.
            print(f"Error: Unknown policy {policy_type}")
            sys.exit(1)


# Configure the System

# Create the system object to hold all simulated components.
system = System()

# Initialize system workload with the specified binary for syscall emulation mode.
system.workload = SEWorkload.init_compatible(args.cmd)

# Create clock domain for the system.
system.clk_domain = SrcClockDomain()
# Set the clock frequency to 1GHz for standard simulation timing.
system.clk_domain.clock = '1GHz'
# Create voltage domain required by clock domain.
system.clk_domain.voltage_domain = VoltageDomain()

# Set memory mode to timing for accurate performance simulation.
# Timing mode models realistic memory access latencies.
system.mem_mode = 'timing'
# Define memory address range; 512MB is sufficient for the workloads.
system.mem_ranges = [AddrRange('512MB')]

# Create the CPU using out-of-order execution model.
# DerivO3CPU provides detailed performance modeling.
system.cpu = DerivO3CPU()

# Create the system bus connecting L2 cache to memory controller.
system.membus = SystemXBar()


# Instantiate and Connect Caches

# Create L1 instruction cache.
system.cpu.icache = L1Cache()
# Create L1 data cache.
system.cpu.dcache = L1Cache()

# Connect L1 instruction cache to CPU instruction port.
system.cpu.icache.cpu_side = system.cpu.icache_port
# Connect L1 data cache to CPU data port.
system.cpu.dcache.cpu_side = system.cpu.dcache_port

# Create L2 bus to connect L1 caches to L2 cache.
system.l2bus = L2XBar()

# Connect L1 instruction cache memory side to L2 bus.
system.cpu.icache.mem_side = system.l2bus.cpu_side_ports
# Connect L1 data cache memory side to L2 bus.
system.cpu.dcache.mem_side = system.l2bus.cpu_side_ports

# Create L2 cache with the specified replacement policy.
# This is the cache being evaluated in the performance comparison.
system.l2cache = L2Cache(policy_type=args.l2_policy)

# Connect L2 cache CPU side to L2 bus.
system.l2cache.cpu_side = system.l2bus.mem_side_ports
# Connect L2 cache memory side to system bus.
system.l2cache.mem_side = system.membus.cpu_side_ports


# Interrupt Controller

# Create interrupt controller required for X86 syscall emulation mode.
system.cpu.createInterruptController()
# Connect interrupt controller PIO port to memory bus.
system.cpu.interrupts[0].pio = system.membus.mem_side_ports
# Connect interrupt controller requestor port to memory bus.
system.cpu.interrupts[0].int_requestor = system.membus.cpu_side_ports
# Connect interrupt controller responder port to memory bus.
system.cpu.interrupts[0].int_responder = system.membus.mem_side_ports

# Connect the system port to memory bus for system-level accesses.
system.system_port = system.membus.cpu_side_ports


# Memory Controller

# Create memory controller to manage DRAM accesses.
system.mem_ctrl = MemCtrl()
# Configure DRAM using DDR3 1600MHz 8x8 configuration.
system.mem_ctrl.dram = DDR3_1600_8x8()
# Set DRAM address range to match system memory range.
system.mem_ctrl.dram.range = system.mem_ranges[0]
# Connect memory controller port to memory bus.
system.mem_ctrl.port = system.membus.mem_side_ports


# Process Setup

# Create process object to represent the workload binary.
process = Process()
# Set process command to the workload binary path from command line.
process.cmd = [args.cmd]
# Assign process to CPU workload.
system.cpu.workload = process
# Create CPU threads required for execution.
system.cpu.createThreads()


# Run Simulation

# Create root object in syscall emulation mode with configured system.
root = Root(full_system=False, system=system)
# Instantiate the simulation hierarchy to prepare for execution.
m5.instantiate()

# Print simulation configuration for verification.
print(f"--- Starting Simulation ---")
print(f"Workload: {args.cmd}")
print(f"L2 Policy: {args.l2_policy}")
print("---------------------------")

# Run the simulation until completion.
# This is the measured workload whose performance is being evaluated.
exit_event = m5.simulate()

# Print simulation completion information.
print(f"Exiting @ tick {m5.curTick()} because {exit_event.getCause()}")