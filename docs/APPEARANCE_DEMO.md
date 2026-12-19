# Desktop appearance demo

This 90-second demonstration covers the Qt interface. No input file or external service is needed. It does not test the underlying processing engine.

| Time | What to do | What to look for |
| --- | --- | --- |
| 0–20 seconds | Press Ctrl+Shift+L twice. | The theme switches both ways. The button names the theme available next and stays the same width. |
| 20–40 seconds | Press Ctrl+Shift+M and watch the switch beneath the sidebar artwork. | The switch moves and changes color. With reduced motion enabled, the decorative artwork stays still. |
| 40–60 seconds | Use Tab or Shift+Tab to focus the artwork, then press Space. | A focus outline appears around the switch. Space changes the same setting as the keyboard shortcut. |
| 60–90 seconds | Select your preferred theme and enable reduced motion. Close and reopen the window. | Both settings persist. Restore your earlier settings if needed. |

The artwork is decorative. It cannot indicate how much work has finished or confirm that a result is correct.

## What the automated checks cover

The standalone appearance test uses temporary preferences and a plain Qt window. It checks names, keyboard access, theme changes, button geometry, and saved settings. It shows and hides an indeterminate widget and compares images of the sidebar to check motion, reduced motion and idle behavior.
