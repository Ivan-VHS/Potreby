# Rift Warden input consumer boundary

Potreby contributes the consumer-side lifecycle and action-namespace review. Rift Warden receives the named action vocabulary \`idle\`, \`tether\`, \`phase-shift\`, \`parry\` and \`pulse-vault\`; Potreby fighter actions such as light/heavy/special/guard are rejected rather than reinterpreted.

DAK remains responsible for raw touch, keyboard, controller and focus events. On background or suspension, only an idle event may cross this boundary. These are policy fixtures, not a running mobile input provider.