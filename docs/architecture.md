# Approved baseline and next design review

MAC_X4B pairs signed 32-bit host and memory operands. A request has 1–128 pairs. Successive memory words occupy four consecutive bytes each. A host beat carries four 32-bit operands. The signed result and accumulator are 72 bits. One logical host request is active. A logical request may require multiple physical packets.

Four independent vaults initially, parameterizable in number, each target a configurable multiplier count (default four), one accumulator and an independent logical read port. Initial block size is 32 bytes and configurable. Memory latency varies. Valid/ready supports stalls. The implemented experiment is read-only; competing writes during MAC processing are excluded. Internal result write-back is under review. Vaults may finish out of order. RCL collects their numerical partial sums. Host and behavioral DRAM are external to the synthesizable subsystem. Throughput depends on accepted operands, memory service, reduction and feedback latency.

## Proposed module boundaries for review

| Module | Hardware counterpart and purpose |
|---|---|
| Host stimulus | External source and sink, drives operand beats and stalls output |
| Simulation clock | Models registering signals on an edge. Evaluate from one immutable state, then commit every module together |
| Memory model | External per-vault read service supplies addressed words after configurable delays |
| Operand buffer | Holds accepted operands until their matching partners and the datapath are available |
| MAC unit | Four products and one running sum per vault. Lane enables must exclude padding |
| Single vault controller | Coordinates requests, matching, issue and completion under stalls |
| RCL | Routes fragments and tracks completion to deliver one sum for the host request |
| Multiple vaults | Replicate the validated controller and exercise independent completion order |

## Post-meeting design method (9 December)

Select one basic address mapping later. Current experiments use one aligned read at a time. For the future memory/controller split, first use the existing traces as contract tests. Move the image, delay script and cursor, pending response and wait counter to the external memory side. Keep the address and remaining request length in the controller. Sample both sides on the same edge, hold stalled data stable and match the scripted traces before trying a second access-dependent latency model.

Compare useful operand pairs supplied per cycle by host and memory with the rate at which compute can accept them. Latency measures cycles to a result; initiation interval (II) measures cycles between accepted groups. Accumulator feedback can limit II even with fast multipliers. Record stalls and utilization before choosing a reduction tree, serial sum or hybrid. Report useful MAC/s (one multiply plus one add counts as one MAC, or two integer operations). Throughput per area requires a documented area estimate or synthesis data. C++ alone gives neither physical area nor power. The meeting's approximate 1 ns per gate is a heuristic; component delays and clock frequency require evidence.

## Implemented single-vault read experiment

SingleVault::start supplies an aligned byte address and a word count from the test driver. SingleVault::step samples one clock edge. The controller tracks the current address and remaining words. The external memory is an immutable array plus one scripted delay per block. A pending block represents the memory port holding a response until accepted. A final partial block carries its valid word count for later pairing. The memory image must cover the whole fetched block. The word count and driver calls are software interfaces.

Hand trace for ten words starting at byte 32, eight words per block, read delays two and one:

| Edge | Read issued | Response visible | Sink accepts | Request done |
|---|---|---|---|---|
| 0 | 32 | — | — | No |
| 1 | — | — | — | No |
| 2, 3 | — | 32, eight valid words | No | No |
| 4 | — | 32, same data | Yes | No |
| 5 | 64 | — | — | No |
| 6 | — | 64, two valid words | No | No |
| 7 | — | 64, same data | Yes | Yes |
| 8 | — | — | — | No |

Completion here means the sink accepted the last memory block. The MAC datapath will have its own retirement event.

SingleVault combines the test memory and read controller. Its clock and scripted-delay cursor advance across requests. PairingVault samples host and block availability before each edge. A group emptied on that edge can refill on the next edge. On an output stall both word positions stay fixed. The reader's finished flag denotes acceptance of the last memory block. The pairing unit's finished flag denotes acceptance of the last valid pair group. The arithmetic reference runs separately.
