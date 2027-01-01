# Windows host integration record — round planner hardening

The Windows host now uses a portable \`RoundPlan\` component instead of storing
slot completion and lock state inside the Win32 window class.

The round-plan contract guarantees:

- exactly eight ordered cells;
- Hand, Foot and Guard as the only accepted action values;
- incomplete plans cannot be locked;
- selected cells remain editable until lock;
- a locked plan cannot be edited or moved through the UI API;
- CPU plans are validated and loaded atomically.

The Windows CI now runs four test executables: canonical procedural combat,
fighter motion, best-of-three series, and the independent round planner.
