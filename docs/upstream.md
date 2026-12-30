# Upstream investigation — 7 December 2026

## Sources and experiment identity

Pinned estwings57/HMC-MAC branch v-1, commit 35174c803dc9053957c277cbf5e62e5c00859aa3. Paths below are relative to third_party/hmc-mac/sources. The upstream LICENSE requires retaining notices, conditions and disclaimer for source distribution and reproducing them for binary distribution. It includes a DRAMSim credit. The submodule preserves the complete source and license. The Makefile enables the MAC paths through HMC_MAC. The separate CasHMC v1.3 README documents runtime INI configuration and gem5 integration. This MAC snapshot uses static headers and builds standalone. No second simulator dependency is needed. [CasHMC](https://github.com/estwings57/CasHMC)

The published manuscript's Fig. 6(a) compares integer HMC-MAC with Cortex-A8 and NEON. The author response attached to the online manuscript has a different Fig. 6(a) about bank interleaving. For the manuscript comparison, obtain the final figure and data or digitize it, match issue-to-system-bus-response boundaries, address distribution/alignment, count sweep, memory state, clocks, and CPU/NEON benchmark and simulation settings. Appendix B discusses counts 5–45. The supplied upstream log is for random traffic. The SPEC CPU2006 traces and read/write trace generator are not a figure-specific workload. No paper curve has been reproduced. [Manuscript and author response](https://www.academia.edu/107603365/HMC_MAC_Processing_in_Memory_Architecture_for_Multiply_Accumulate_Operations_with_Hybrid_Memory_Cube)

## Request path and clocks

RunSim.cpp:60–150 and 264–315 parse issue CPU cycle, 0x-prefixed physical address, operation and execution count, retry host admission, and advance the wrapper through the requested window. Random traffic and trace/trace_generator/TraceGen.cpp generate reads/writes. Use file mode for MACs. SimConfig.h sets the CPU period to 0.5 ns. CasHMCWrapper.cpp:253–335 advances controller, downstream link masters, serialized links, HMC according to its clock phase, upstream links and host receivers. HMC.cpp:75–90 advances link slaves, crossbar, vault controllers, DRAM and link masters in that order. Module clocks and delays distinguish HMC ticks (0.8 ns) from CPU ticks. HMCController.cpp:51,139 measures host acceptance to returned response. CasHMCWrapper.cpp:625–653,913–925 converts transaction/link samples with CPU period and vault samples with tCK. These intervals overlap.

## Memory and mapping

DRAMConfig.h:20–79 sets 32 vaults, eight banks/vault, 16384 rows and 1024 bytes/row (4 GiB). Default block 32 B, selectable through 256 B. With HMC_MAC, low-to-high bits are offset [4:0], bank [7:5], vault [12:8], column group [17:13], row [31:18]. VaultController.cpp:665–693 returns a block-aligned byte column. The conventional compile path swaps vault/bank order. CrossbarSwitch.cpp:68–187 compares the first and last operand's 256-byte vault regions for MAC; ordinary requests use a length threshold. VaultController.cpp:572–596 advances by block and reserves queue slots for ACT and READ. No host virtual-page translation or page split was identified on this path. The paper discusses host-side splitting across pages. Its reviewer response also describes a vault-low mapping option. Confirm the intended paper configuration before calibrating.

Per-bank queues, open-page scheduling, eight consecutive accesses to a row, low-power behavior and timing checks govern issue. CommandQueue.cpp:65 onward applies bank locks, arbitrates commands and checks bank readiness. DRAM.cpp and BankState.cpp model command/bank transitions. HMC.cpp:39 staggers refresh; VaultController.cpp:468–478 reloads the refresh countdown using 7800 ns / tCK. DRAMConfig.h derives CL=13, tRCD=13, tRP=10 and tRRD=4 HMC ticks. CWL is declared unsigned and initialized to 3.2, yielding 3. These are upstream parameters only.

## MAC service and return

Transaction.h/.cpp hold operation, address, size, count and trace metadata. Packet.cpp:43–58 assigns a modulo-2048 tag and uses synthetic payload words when CRC is enabled. No numerical host vector, addressable operand values, MAC register file or four explicit arithmetic lanes were identified on this path. The paper describes operand pairing and reduction. The source models service per returned DRAM command. X and L select fixed and floating operation classes, with 4, 8 or 16 bytes per operand. VaultController.cpp:559–590 consumes up to 8, 4 or 2 pairs per 32-byte read respectively.

VaultController.cpp:100–124,286–366,399–402: atomicCMD is the current returned command. pendingAtomicCMD queues other returns. lastMAC marks a return when no further matching pending-read tag remains at the check. Integer/floating counters start at atmMUL+1=4 or atmFMUL+1=5. A newly installed integer command before the service block at tick t decrements 4 to 3 at t, reaches zero at t+3, then completes at t+4. A queued successor installed in the completion branch first decrements on the next tick and completes at t+9 if continuously busy. That gives five ticks between these integer command retirements, not a per-product pipeline specification. For lastMAC the code enqueues ACT and a 32-byte result WRITE and may generate the response immediately. Host latency need not include retirement of the write. Our baseline requires no memory writes.

CrossbarSwitch.cpp:86–122,194–264 copies the original tag for each fragment. A response removes one matching tag. The first returned packet is held and the last matching return permits a combined response. This permits different vault arrival orders without adding numerical partial sums. Our RCL must also do the signed addition.

## Packet limits and review items

The manuscript allocates seven execution-count bits across reserved fields. This gives 128 bit patterns; confirm how 128 is represented. Packet.h:89 uses unsigned macSize; Packet.cpp:171–203 uses RES in CRC header/tail assembly, with no count packing apparent there. Count metadata survives through C++ object copies. HMCController.cpp:232–237 uses 1 + ceil(N/4.0) FLITs for all six types. This accounts for X4B host bytes, including a partially filled final 16-byte FLIT; applying it unchanged to eight- or sixteen-byte operands merits review.

* For a request starting at 0xe0 with nine X4B pairs, the split is eight plus one. CrossbarSwitch.cpp:113 computes segment length using integer division inside ceil, giving the one-pair segment one total FLIT instead of two.
* At 0xfc with two X4B pairs, CrossbarSwitch.cpp:105–109 rounds the start down to 0xe0 and computes eight pairs before 0x100. Only one fits. Unsigned remaining count can wrap. This is a source walkthrough; the aligned sweep did not exercise it.
* At 0x21c with two pairs in different blocks of the same vault, VaultController.cpp:559,584–589 consumes both in one read. Confirm required base alignment before interpreting source results.
* RunSim.cpp:135–150,277–287 initializes macSize for MAC lines and dataSize for ordinary lines, then uses both locals. The unused field can be indeterminate. Packet.cpp:28,79 indexes element 256 of a 256-entry CRC table. These compiler/source findings were left intact. Their relationship to any observed abort is unverified.
* A 5-bit LNG field represents values through 31 directly (Packet.cpp:179). For X4B the default empty retry ring admits strictly fewer than 32 FLITs (LinkMaster.cpp:297–305). N=120 takes 31, N=121 takes 32, N=128 takes 33 and also exceeds the 32-FLIT link buffer. The first aligned sweep completed through 120; this transport observation does not establish legal physical HMC payloads.

## Build and smoke test

Fresh source checkout on macOS 27.2.1 arm64. The default make -j4 used Homebrew g++ 14.2.0 and failed in its fixed stdint.h looking for sys/_types/_int8_t.h. The compile rule hardcodes g++, so setting CXX alone does not select the compile driver. PATH=/usr/bin:/bin make -j4 selected Apple's g++ driver (Apple Clang 21); original flags -O3 -g -DDEBUG_LOG -DHMC_MAC. Build succeeded with the CWL conversion and CRC table warnings described above. No compatibility patch applied. The submodule is pristine; build a disposable checkout for experiments.

    git clone --local third_party/hmc-mac /tmp/hmc-mac-experiment
    cd /tmp/hmc-mac-experiment
    PATH=/usr/bin:/bin make -j4
    printf '0 0x200 MAC_X4B 4' > smoke.trc
    ./HMC-MAC -c 10000 -t file -f smoke.trc

The smoke trace completed twice. The result log reported 1 atomic, 1 request, 1 response, 1 completed transaction and zero retries. Transaction mean 41.5 ns (83 CPU ticks), link 38 ns, vault 26.4 ns (33 HMC ticks). These counters and the nonzero latency establish a completed response. The simulator produces no dot-product value.

From the team root, run python3 scripts/upstream_sweep.py /tmp/hmc-mac-experiment/HMC-MAC. Each count uses a fresh process and directory, the same address and 10000 CPU ticks. results/upstream-counts.csv records the first full sweep. Blank latency means no completed transaction in the window. Counts 1, 4 and 8 share 41.5 ns; 9 and 16 share 45.5 ns. Crossing eight pairs requires another memory read. Other delays include packet serialization and arbitration. Counts 121–128 all returned zero responses. A second full sweep attempt ended with SIGABRT at count 7 after counts 1–6 completed. Root cause remains open. RunSim.cpp:249 seeds from wall time, so a fixed trace does not fix every source of variation. Retain the first sweep as exploratory measurements only.

Stabilization check, 7 December: a further repeat of the same sweep produced four rows, then the process aborted at count 5 (SIGABRT). The cause remains unknown. The runner now bounds each invocation to 60 seconds of wall time and validates completion counters and latency units. Wall time is only a hang guard. The original CSV is preserved.

## 9 December · What the modeled result write does

Source references below use the pinned revision identified above. The MAC request becomes a read in VaultController.cpp:559–590. On a returned command the controller detects the final matching pending read and selects service time (lines 100–124). For integer MAC, atmMUL+1 initializes a four-HMC-clock countdown (DRAMConfig.h:42–53; VaultController.cpp:287,399–402). This models arithmetic service, separately from write scheduling.

On the last MAC service completion, VaultController.cpp:290–319 copies the atomic command into an ACTIVATE and a 32-byte WRITE or WRITE_P. The copy retains the triggering command's bank, column and row (DRAMCommand.cpp:38–45). This is the command marked last by return tracking, with no separately encoded architectural destination. Generic atomic handling also enqueues result writes, typically 16 bytes (VaultController.cpp:325–349). The 32-byte path and preceding ACTIVATE are MAC-specific.

The queue arbitrates command issue (CommandQueue.cpp:108,449). A selected write schedules WRITE_DATA after WL (VaultController.cpp:242–246,450–464). DRAM::receiveCMD updates bank timing and discards WRITE_DATA (DRAM.cpp:99–130). These events consume modeled resources. There is no numerical partial sum or update of addressable operand values on this path.

For the ordinary nonposted MAC, MakeRespondPacket runs when the write is enqueued (VaultController.cpp:301–319); vault latency stops during response creation (line 158). CrossbarSwitch.cpp:194–264 combines segmented responses by tag. Host transaction latency ends at response reception (HMCController.cpp:139). Write completion is not a prerequisite for either measurement. Writes can still delay other commands sharing the resources. Paper section 3.4 describes returning a local sum to RCL; it does not specify the address, representation or visibility of a numerical result write.

Recommendation for a future reproduction configuration: model resource occupancy with a timing-only write and measure response and resource release separately. Adding a fixed delay to every MAC response would enforce a dependency absent from this path. A functional result write would change future read values and needs an explicit destination, value width, ordering and visibility policy. Keeping the current read-only experiment is appropriate for functional pairing; it omits that resource contention. No write-back option has been implemented or approved.

## 30 December · Team model status

The team subsequently approved timing-only write-back for reproduction studies. The integrated C++ model now offers an explicit per-vault occupancy duration under G4. It reserves time without simulating the upstream ACT/WRITE command schedule. The earlier source observations, incomplete responses and aborts remain historical evidence. Figure 6(a) is still open.
