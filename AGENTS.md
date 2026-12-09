# Working agreement

Ask the students before making any new architecture or software design decision, including choices about APIs, behavior, dependencies and implementation strategy. Explain the options and their trade-offs briefly, give a recommendation, and ask a concrete question. Wait for explicit approval before implementing the choice. Record the approved decision in docs/decisions.md. Continue routine work covered by an existing decision.

Teach and discuss engineering choices in concise, simple English. Explain new terms before using them. Ask concrete questions with Alon and Bar together. Write code, comments, documentation and commits in English. Explain hardware roles and verify milestones by building and testing. Report actual outcomes and retain failures. Never push, merge or rewrite history without explicit approval.

Read available requirements, decision records, project instructions and open questions first. Newer explicitly approved decisions take precedence over older snapshots. Label paper claims, upstream observations, approved requirements, provisional assumptions and proposals separately. Keep the decision log and supervisor questions current. Never infer approval from an experiment.

Use the approved baseline in docs/architecture.md. R1 covers signed arithmetic including RTL, R2 request handling and aggregation, R3 cycle modeling, R4 paper reproduction, R5 synthesizable RTL, R6 RTL verification against an independent reference, R7 performance and R8 synthesis through GDSII. Require acceptance evidence before closing each. Preserve the software oracle independently of timing, upstream and RTL.

Present alternatives, trade-offs and a recommendation and get approval before implementing mapping, bank count, page handling, memory scheduling/detail, outstanding reads, datapath latency, initiation interval, pipeline or reduction, RCL aggregation, buffers, completion counters/masks, tags, reset, address width, encoding, host streaming/partial beats, invalid hardware requests, added concurrency or physical constraints. Keep DRAM cells, analog and host outside the RTL scope. Validate a single vault with hand-calculated traces before building a multi-vault model. Keep physical timing, model cycles, initiation interval and mathematical accuracy distinct.

Build with CMake and CTest. Test Debug and Release and consider sanitizers. Record deterministic seeds. Keep dependency pins, notices and upstream behavior intact. Document suspected upstream defects separately. Exclude generated binaries and large artifacts.

Read changes.md before changing the project. Update it in the same change every time you add, edit, move or remove project files, settings or documentation. Record the date, affected files, what changed, why, how it was verified and any open issue. Group related edits in one entry and preserve earlier entries. After each change, briefly tell the students in plain English what changed and why. Give more detail when asked.

Use the 9 December D1–D6 entry in docs/decisions.md for approved future directions. Ask about unresolved implementation choices. Keep private meeting transcripts outside the repository.
