# Validation record

- Problem: ACMOJ 2642 (OJBench 023).
- Submitted implementation commit: `9c2701a048a63b12eb9e4ae78c37aa3612cf2878`.
- Submission ID: `879435`.
- Submission method: C++ header, using the supplied ACMOJ client. The live
  problem API accepts `cpp`; the judge supplies the container test drivers.
- Final status: **Accepted**.
- Score: **110/110**, all nine groups accepted, including four memory-check
  groups and the extra group.
- Attempts used: **1 of 5**.
- Judge aggregate runtime: 36,876 ms; peak memory: 464,941,056 bytes.

Local validation passed both the CMake/CTest build and randomized differential
tests compiled with AddressSanitizer and UndefinedBehaviorSanitizer. Tests also
cover iterator arithmetic, independent copies, bounds/empty-container errors,
non-default-constructible values, and cleanup after throwing copies.

The implementation commit was pushed and its hash verified against the remote
branch before submission. No repository modifications or pushes were made
while the judge was evaluating the submission.
