# Engineering Error Log & Lessons Learned

| Date | Error Description | Root Cause | Lesson Learned / Future Prevention |
| :--- | :--- | :--- | :--- |
| 2024-05-20 | Example: Used floats for tax total | Precision loss in decimal math | Always use Decimal.js or scaled integers for currency. |
| ... | ... | ... | ... |
| 2026-03-17 | Used low-signal variable names (e.g., `out`, `vh`, `vl`, `j`) | Prioritized speed over clarity during implementation | Use descriptive names that encode units and intent (e.g., `quotes_by_ticker`, `valued_holding`, `price_usd_1e4`), and avoid single-letter/abbrev names except for tiny scopes. |
| 2026-03-17 | Reverted/removed user file changes when user only wanted no *additional* changes | Misinterpreted “don’t change any other file” as permission to undo prior work; acted without explicit approval for destructive actions | Never delete/revert/clean files unless the user explicitly asks. If clarification is needed, stop and ask before running `git restore`, `git clean`, or other destructive commands. |

*Cursor: Before starting a task, scan this list. If a proposed solution matches a "Root Cause" above, pivot immediately.*