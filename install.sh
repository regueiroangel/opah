#!/bin/sh
# Installs the latest opah release for the current user. No root needed.
#   curl -fsSL https://raw.githubusercontent.com/regueiroangel/opah/main/install.sh | sh
set -eu

# The whole script is one function, so a download cut in half runs nothing.
main() {
    base=https://github.com/regueiroangel/opah/releases/latest/download
    case "$(uname -s) $(uname -m)" in
        "Linux x86_64") name=opah-linux-x86_64 ;;
        "Darwin arm64") name=opah-macos-arm64 ;;
        *) echo "There is no opah build for $(uname -s) $(uname -m)." >&2; exit 1 ;;
    esac
    tmp=$(mktemp -d)
    trap 'rm -rf "$tmp"' EXIT
    echo "Downloading $name..."
    curl -fL --proto '=https' --progress-bar -o "$tmp/$name.tar.gz" "$base/$name.tar.gz"
    curl -fsSL --proto '=https' -o "$tmp/SHA256SUMS.txt" "$base/SHA256SUMS.txt"
    (
        cd "$tmp"
        grep "  $name.tar.gz\$" SHA256SUMS.txt >sum
        if command -v sha256sum >/dev/null; then sha256sum -c sum >/dev/null; else shasum -a 256 -c sum >/dev/null; fi
    )
    tar -C "$tmp" -xzf "$tmp/$name.tar.gz"
    if [ "$(uname -s)" = Darwin ]; then
        app=$HOME/Applications/Opah.app
        rm -rf "$app"
        mkdir -p "$app/Contents/MacOS"
        cp "$tmp/opah/opah" "$app/Contents/MacOS/opah"
        cat >"$app/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
    <key>CFBundleName</key><string>Opah</string>
    <key>CFBundleIdentifier</key><string>io.github.regueiroangel.opah</string>
    <key>CFBundleExecutable</key><string>opah</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>NSHighResolutionCapable</key><true/>
</dict></plist>
PLIST
        "$app/Contents/MacOS/opah" --version
        echo "Opah is installed. Open it from Applications in your home folder."
        return
    fi
    mkdir -p "$HOME/.local"
    cp -R "$tmp/opah/." "$HOME/.local/"
    bin=$HOME/.local/bin
    # The menu must find the program even where ~/.local/bin is not in its PATH.
    sed -i "s|^Exec=opah|Exec=$bin/opah|; s|^TryExec=opah|TryExec=$bin/opah|" "$HOME/.local/share/applications/opah.desktop"
    if command -v update-desktop-database >/dev/null; then update-desktop-database -q "$HOME/.local/share/applications" || true; fi
    "$bin/opah" --version
    echo "Opah is installed. Open it from your applications menu."
    case ":$PATH:" in
        *":$bin:"*) ;;
        *)
            case "${SHELL:-}" in */zsh) rc=$HOME/.zshrc ;; */bash) rc=$HOME/.bashrc ;; *) rc=$HOME/.profile ;; esac
            line='export PATH="$HOME/.local/bin:$PATH"'
            grep -qxF "$line" "$rc" 2>/dev/null || printf '\n%s\n' "$line" >>"$rc"
            echo "Open a new terminal before you run it." ;;
    esac
}
main
