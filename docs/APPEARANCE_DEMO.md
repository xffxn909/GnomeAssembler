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

The main-window test checks the window title, controls, editable numeric
fields and layout with separate temporary preferences. CTest uses Qt's
offscreen platform for both tests. On Windows it also supplies the runtime
directories without changing the user's system settings.

The Windows desktop workflow checks each push and pull requests targeting
`main`. Debug and Release jobs retain the JUnit XML and CTest log for 14 days.
Each artifact name includes the tested SHA. For a pull request this can be
GitHub's temporary merge commit.

## Desktop build metadata

The desktop link step writes `build-info.json` beside the executable. It
records the CMake version of the project, build configuration, Git commit,
tracked changes and executable SHA-256. Without Git history the commit is
`unknown` and the tracked-change flag is `null`. Untracked files are excluded.

The CMake install component `Desktop` stages only the executable and its
matching manifest. Use a new, empty directory under `dist/` for each package.
Staging rejects a mismatched checksum or a nonempty destination. Keep the
manifest in the package alongside the executable. This step excludes test
programs, build caches and logs. Qt runtime files are separate and the
staged pair alone is not a portable distribution.
