# DAK Anthem — Game Input and Lifecycle Contract v1

**Owner:** Potreby owns game-specific input mapping, gameplay state and acceptance scenarios. DAK Anthem owns device input discovery, permission boundaries, app lifecycle and OS-level focus/background policy. HopeYouRise remains the reusable engine owner.

## Mobile integration boundary

A mobile game receives normalized touch, pointer, keyboard, game-controller and orientation events through a versioned host adapter. The game must not read raw device nodes, open privileged input devices, or assume that a hardware key exists on every phone or tablet.

## Input model

- Touch contacts carry stable contact IDs, timestamps, coordinates in logical display space and a lifecycle phase.
- Gesture recognition belongs to the application unless the gesture is reserved by the OS navigation policy.
- Game-controller buttons and axes are exposed only after device enumeration and user permission where required.
- Orientation and posture changes are explicit events; the application may request a preferred orientation but the OS can deny or defer the request.
- Input cancellation is delivered when focus is lost, the device suspends, the application is interrupted or a display topology changes.

## Lifecycle model

The application must distinguish foreground, visible, background, suspended, resuming and terminated. On backgrounding, save an application-owned checkpoint within a bounded budget; do not assume the process remains resident. Resume must tolerate lost input contacts, changed viewport, audio-route changes and a recreated graphics surface.

## Acceptance scenarios

1. A touch drag is cancelled exactly once when the OS takes a system navigation gesture.
2. A Bluetooth gamepad disconnect invalidates its old handle without crashing gameplay.
3. A phone call or system overlay moves the app out of foreground and suspends active input safely.
4. A tablet keyboard/pointer attaches without breaking touch input.
5. Folding/unfolding a device delivers a viewport/posture update and does not reuse stale surface dimensions.

These contracts describe a game consumer boundary. They do not certify that DAK Anthem's native input or lifecycle services are already implemented.
