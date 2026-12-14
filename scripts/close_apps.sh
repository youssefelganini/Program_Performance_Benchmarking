#!/bin/sh
# Gracefully close visible desktop windows before benchmarking, leaving terminals open.
set -eu

os_name=$(uname -s 2>/dev/null || echo unknown)

case "$os_name" in
    Linux*)
        if ! command -v wmctrl >/dev/null 2>&1; then
            printf '%s\n' "Cannot close app windows: install wmctrl with: sudo apt install wmctrl" >&2
            exit 1
        fi
        windows=$(wmctrl -lx) || {
            printf '%s\n' "wmctrl could not list windows. Use an X11-compatible desktop session." >&2
            exit 1
        }

        printf '%s\n' "$windows" | while IFS= read -r line; do
            [ -n "$line" ] || continue
            window_id=$(printf '%s\n' "$line" | awk '{print $1}')
            wm_class=$(printf '%s\n' "$line" | awk '{print tolower($4)}')

            case "$wm_class" in
                *terminal*|*xterm*|*alacritty*|*kitty*|*wezterm*|*konsole*|*tilix*|*terminator*|*foot*|*urxvt*|*tabby*)
                    continue
                    ;;
            esac

            wmctrl -ic "$window_id" || true
            printf 'Requested close for window %s (%s)\n' "$window_id" "$wm_class" >&2
        done
        ;;
    Darwin*)
        if ! command -v osascript >/dev/null 2>&1; then
            printf '%s\n' "Cannot close app windows: osascript is unavailable." >&2
            exit 1
        fi
        osascript \
            -e 'tell application "System Events" to set appNames to name of every application process whose visible is true' \
            -e 'repeat with appName in appNames' \
            -e 'set app to contents of appName' \
            -e 'if app is not "Finder" and app is not "Terminal" and app is not "iTerm2" and app is not "Alacritty" and app is not "kitty" and app is not "WezTerm" and app is not "Tabby" then' \
            -e 'try' \
            -e 'tell application app to quit' \
            -e 'end try' \
            -e 'end if' \
            -e 'end repeat'
        ;;
    MINGW*|MSYS*|CYGWIN*)
        powershell.exe -NoProfile -Command '$exclude = @("WindowsTerminal", "OpenConsole", "mintty", "cmd", "powershell", "pwsh", "conhost"); Get-Process | Where-Object { $_.MainWindowHandle -ne 0 -and $exclude -notcontains $_.ProcessName } | ForEach-Object { [void]$_.CloseMainWindow() }; Start-Sleep -Seconds 3'
        ;;
    *)
        printf 'Automatic app closing is not configured for %s. Close other apps manually and run the benchmark binary directly.\n' "$os_name" >&2
        exit 1
        ;;
esac

# Give applications time to finish their normal close handling before measurement.
case "$os_name" in Darwin*) sleep 3 ;; MINGW*|MSYS*|CYGWIN*) : ;; *) sleep 3 ;; esac
