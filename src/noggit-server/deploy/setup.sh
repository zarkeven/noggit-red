#!/usr/bin/env bash
# Noggit Live Session server setup for Ubuntu / Linux (the Windows version is "Setup Server.bat").
#
#   bash src/noggit-server/deploy/setup.sh                 # finds build-server/noggit-server
#   bash setup.sh --server /path/to/noggit-server          # or name the binary
#
# Asks for the port and password, a subdomain, operators with passkeys, and whether the server
# should start with the computer. Writes ServerConfig/server.json and ServerConfig/ops.json
# (password and passkeys only as salted SHA-256 hashes, the same format the server reads).
#
# Start with the computer = a systemd service: the binary goes to /usr/local/bin, it runs as
# the "noggit" system user, and maps and config live in /var/lib/noggit-server (needs sudo).
# Otherwise the config goes to ServerConfig/ next to the binary and you start it yourself.

set -euo pipefail

SERVICE=noggit-server
SERVICE_HOME=/var/lib/noggit-server
UNIT_FILE=/etc/systemd/system/noggit-server.service
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

c_title=$'\e[36m'; c_warn=$'\e[33m'; c_err=$'\e[31m'; c_ok=$'\e[32m'; c_off=$'\e[0m'
[ -t 1 ] || { c_title=; c_warn=; c_err=; c_ok=; c_off=; }
title() { printf '\n%s== %s ==%s\n' "$c_title" "$1" "$c_off"; }
warn() { printf '%s  %s%s\n' "$c_warn" "$1" "$c_off"; }
die() { printf '%s%s%s\n' "$c_err" "$1" "$c_off" >&2; exit 1; }

ask() { # ask <prompt> -> $REPLY (trimmed)
  local line
  IFS= read -r -p "$1" line || line=
  line="${line#"${line%%[![:space:]]*}"}"; REPLY="${line%"${line##*[![:space:]]}"}"
}
ask_secret() {
  local line
  IFS= read -r -s -p "$1" line || line=
  echo
  REPLY="$line"
}
ask_yes_no() {
  while true; do
    ask "$1 (yes/no): "
    case "${REPLY,,}" in
      y|yes) return 0 ;;
      n|no) return 1 ;;
      *) warn 'Please answer yes or no.' ;;
    esac
  done
}

random_hex() { od -An -tx1 -N"$1" /dev/urandom | tr -d ' \n'; }
new_passkey() { # 20 characters, no look-alikes (0/O, 1/l/I)
  local alphabet='abcdefghijkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789' out='' b
  for b in $(od -An -tu1 -N20 /dev/urandom); do out+="${alphabet:$((b % ${#alphabet})):1}"; done
  printf '%s' "$out"
}
# Must match the server: lower-case hex of sha256(UTF-8(salt + secret)).
secret_hash() { printf '%s%s' "$1" "$2" | sha256sum | cut -d' ' -f1; }
json_escape() { local s="${1//\\/\\\\}"; printf '%s' "${s//\"/\\\"}"; }

PY=
for candidate in python3 python; do
  if command -v "$candidate" >/dev/null 2>&1 && "$candidate" -c 'import json' >/dev/null 2>&1; then
    PY="$candidate"; break
  fi
done
# json_read <file> <python expression on d>: prints the result, nothing if missing/unreadable
json_read() {
  [ -n "$PY" ] && [ -r "$1" ] || return 0
  # tr: a Windows Python ends lines with CRLF
  "$PY" - "$1" "$2" 2>/dev/null <<'EOF' | tr -d "\r" || true
import json, sys
try:
    d = json.load(open(sys.argv[1], encoding='utf-8'))
    r = eval(sys.argv[2])
    if r is not None: print(r)
except Exception:
    pass
EOF
}

SUDO=
[ "$(id -u)" -eq 0 ] || SUDO=sudo

# ------------------------------------------------------------------ find the server binary
BIN=
while [ $# -gt 0 ]; do
  case "$1" in
    --server) BIN="${2:-}"; shift 2 ;;
    -h|--help) sed -n '2,13p' "$0"; exit 0 ;;
    *) die "Unknown argument: $1 (see --help)" ;;
  esac
done
if [ -z "$BIN" ]; then
  for candidate in "$SCRIPT_DIR/noggit-server" "$SCRIPT_DIR/../../../build-server/noggit-server" \
                   "$PWD/build-server/noggit-server" "$PWD/noggit-server" /usr/local/bin/noggit-server; do
    if [ -x "$candidate" ]; then BIN="$candidate"; break; fi
  done
fi
[ -n "$BIN" ] && [ -x "$BIN" ] || die "noggit-server was not found. Build it first (see docs/live_session.md) or pass --server <path>."
BIN="$(cd "$(dirname "$BIN")" && pwd)/$(basename "$BIN")"
BIN_DIR="$(dirname "$BIN")"

printf '%sNoggit Live Session server setup%s\n' "$c_ok" "$c_off"
echo "Server binary: $BIN"

# Current settings (re-running keeps them as defaults): the service's, else the local ones.
OLD_DIR="$BIN_DIR/ServerConfig"
[ -r "$SERVICE_HOME/ServerConfig/server.json" ] && OLD_DIR="$SERVICE_HOME/ServerConfig"
OLD_PORT="$(json_read "$OLD_DIR/server.json" "d.get('port')")"
OLD_SALT="$(json_read "$OLD_DIR/server.json" "d.get('password_salt')")"
OLD_HASH="$(json_read "$OLD_DIR/server.json" "d.get('password_sha256')")"

# ------------------------------------------------------------------ port and password
title 'Port and password'
DEFAULT_PORT="${OLD_PORT:-4810}"
while true; do
  ask "TCP port editors connect to (Enter = $DEFAULT_PORT): "
  PORT="${REPLY:-$DEFAULT_PORT}"
  if [[ "$PORT" =~ ^[0-9]+$ ]] && [ "$PORT" -ge 1 ] && [ "$PORT" -le 65535 ]; then break; fi
  warn 'Enter a number from 1 to 65535.'
done

PW_SALT=; PW_HASH=
while true; do
  if [ -n "$OLD_HASH" ]; then hint='Enter = keep the current password'; else hint='Enter = no password (not recommended)'; fi
  ask_secret "Server password ($hint): "
  pw="$REPLY"
  if [ -z "$pw" ]; then
    if [ -n "$OLD_HASH" ]; then PW_SALT="$OLD_SALT"; PW_HASH="$OLD_HASH"
    else warn 'No password: anyone who can reach the port can join and edit.'; fi
    break
  fi
  ask_secret 'Type the password again: '
  if [ "$pw" != "$REPLY" ]; then warn 'The passwords do not match. Try again.'; continue; fi
  PW_SALT="$(random_hex 16)"; PW_HASH="$(secret_hash "$PW_SALT" "$pw")"
  break
done
unset pw

# ------------------------------------------------------------------ 1. subdomain
title 'Domain'
DOMAIN=
if ask_yes_no 'Will it run under a subdomain (for example noggit.example.com)?'; then
  while true; do
    ask 'Domain: '
    DOMAIN="${REPLY,,}"; DOMAIN="${DOMAIN#*://}"; DOMAIN="${DOMAIN%%[:/]*}"; DOMAIN="${DOMAIN%.}"
    if [[ ${#DOMAIN} -le 253 && "$DOMAIN" =~ ^([a-z0-9]([a-z0-9-]{0,61}[a-z0-9])?\.)+[a-z][a-z0-9-]{0,62}$ ]]; then break; fi
    warn 'That is not a valid domain name. Example: noggit.example.com'
  done
  ips="$(getent ahostsv4 "$DOMAIN" 2>/dev/null | awk '{print $1}' | sort -u | paste -sd, - || true)"
  if [ -n "$ips" ]; then
    echo "  $DOMAIN points to: ${ips//,/, }"
    echo "  It should be this machine's public IP."
  else
    warn "$DOMAIN does not resolve yet. Add a DNS A record pointing to this machine's public IP."
  fi
  echo "  Editors will join with: $DOMAIN:$PORT"
fi

# ------------------------------------------------------------------ 2. operators
title 'Operators'
echo "Operators can kick, ban and force check-in anyone's tiles. Each one gets a unique passkey,"
echo "which they type in Noggit's Join dialog under \"Host key / passkey\" (with their name)."
OP_NAMES=(); OP_SALTS=(); OP_HASHES=(); NEW_NAMES=(); NEW_KEYS=()
# existing operators as "name<TAB>salt<TAB>hash" lines
EXISTING="$(json_read "$OLD_DIR/ops.json" "'\n'.join((e if isinstance(e, str) else e.get('name', '')) + '\t' + ('' if isinstance(e, str) else e.get('salt', '')) + '\t' + ('' if isinstance(e, str) else e.get('passkey_sha256', '')) for e in d)")"
keep_existing() {
  local name salt hash
  while IFS=$'\t' read -r name salt hash; do
    [ -n "$name" ] || continue
    OP_NAMES+=("$name"); OP_SALTS+=("$salt"); OP_HASHES+=("$hash")
  done <<< "$EXISTING"
}
if ask_yes_no 'Do you want to set up Operators?'; then
  if [ -n "$EXISTING" ]; then
    echo "  Current operators: $(cut -f1 <<< "$EXISTING" | paste -sd, - | sed 's/,/, /g')"
    if ask_yes_no '  Keep the current operators?'; then keep_existing; fi
  fi
  while true; do
    ask 'Operator name, as they type it in Noggit (Enter = done): '
    name="$REPLY"
    [ -n "$name" ] || break
    if [[ "$name" == *$'\t'* ]]; then warn 'No tabs in names, please.'; continue; fi
    dup=0
    for n in "${OP_NAMES[@]+"${OP_NAMES[@]}"}"; do [ "${n,,}" = "${name,,}" ] && dup=1; done
    if [ "$dup" = 1 ]; then warn "$name is already an operator."; continue; fi
    while true; do
      ask "Passkey for $name (Enter = generate one): "
      key="${REPLY:-$(new_passkey)}"
      if [ ${#key} -lt 8 ]; then warn 'Use at least 8 characters.'; continue; fi
      if [[ "$key" =~ [[:space:]] ]]; then warn 'No spaces, please.'; continue; fi
      taken=0
      for i in "${!OP_NAMES[@]}"; do
        if [ -n "${OP_HASHES[$i]}" ] && [ "$(secret_hash "${OP_SALTS[$i]}" "$key")" = "${OP_HASHES[$i]}" ]; then taken=1; fi
      done
      if [ "$taken" = 1 ]; then warn 'Another operator already has that passkey. Each one must be unique.'; continue; fi
      break
    done
    salt="$(random_hex 16)"
    OP_NAMES+=("$name"); OP_SALTS+=("$salt"); OP_HASHES+=("$(secret_hash "$salt" "$key")")
    NEW_NAMES+=("$name"); NEW_KEYS+=("$key")
    echo "  Added $name."
  done
else
  keep_existing
fi

# ------------------------------------------------------------------ 3. start with the computer
title 'Start with the computer'
AUTOSTART=0
ask_yes_no 'Do you want to have the server restart on computer restart?' && AUTOSTART=1
HAVE_SYSTEMD=0
command -v systemctl >/dev/null 2>&1 && [ -d /run/systemd/system ] && HAVE_SYSTEMD=1
if [ "$AUTOSTART" = 1 ] && [ "$HAVE_SYSTEMD" = 0 ]; then
  warn 'systemd is not running here, so the server cannot be set to start with the computer.'
  AUTOSTART=0
fi

# ------------------------------------------------------------------ write the config
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
{
  printf '{\n  "port": %s' "$PORT"
  [ -n "$PW_HASH" ] && printf ',\n  "password_salt": "%s",\n  "password_sha256": "%s"' "$PW_SALT" "$PW_HASH"
  [ -n "$DOMAIN" ] && printf ',\n  "public_address": "%s"' "$DOMAIN"
  printf '\n}\n'
} > "$TMP/server.json"
{
  printf '['
  for i in "${!OP_NAMES[@]}"; do
    [ "$i" -gt 0 ] && printf ','
    printf '\n  { "name": "%s"' "$(json_escape "${OP_NAMES[$i]}")"
    [ -n "${OP_HASHES[$i]}" ] && printf ', "salt": "%s", "passkey_sha256": "%s"' "${OP_SALTS[$i]}" "${OP_HASHES[$i]}"
    printf ' }'
  done
  [ ${#OP_NAMES[@]} -gt 0 ] && printf '\n'
  printf ']\n'
} > "$TMP/ops.json"

if [ "$AUTOSTART" = 1 ]; then
  CFG_DIR="$SERVICE_HOME/ServerConfig"
  [ -z "$SUDO" ] || echo "  sudo is needed to install the service."
  if [ "$BIN" != /usr/local/bin/noggit-server ]; then
    $SUDO install -m 755 "$BIN" /usr/local/bin/noggit-server
  fi
  id noggit >/dev/null 2>&1 || $SUDO useradd --system --home "$SERVICE_HOME" --shell /usr/sbin/nologin noggit
  $SUDO install -d -m 750 -o noggit -g noggit "$SERVICE_HOME"
  $SUDO install -d -m 700 -o noggit -g noggit "$CFG_DIR"
  $SUDO install -m 600 -o noggit -g noggit "$TMP/server.json" "$CFG_DIR/server.json"
  $SUDO install -m 600 -o noggit -g noggit "$TMP/ops.json" "$CFG_DIR/ops.json"
  cat > "$TMP/unit" <<EOF
# Written by setup.sh. Settings: $CFG_DIR/server.json (run setup.sh again to change them).
[Unit]
Description=Noggit Live Session server
After=network-online.target
Wants=network-online.target

[Service]
User=noggit
Group=noggit
# optional; NOGGIT_SERVER_PASSWORD here would override the password in server.json
EnvironmentFile=-/etc/noggit-server.env
ExecStart=/usr/local/bin/noggit-server --data $SERVICE_HOME --config $CFG_DIR
KillSignal=SIGTERM
TimeoutStopSec=60
Restart=on-failure
RestartSec=5
StateDirectory=noggit-server
WorkingDirectory=$SERVICE_HOME
NoNewPrivileges=yes
ProtectSystem=strict
ProtectHome=yes
PrivateTmp=yes
ReadWritePaths=$SERVICE_HOME

[Install]
WantedBy=multi-user.target
EOF
  $SUDO install -m 644 "$TMP/unit" "$UNIT_FILE"
  $SUDO systemctl daemon-reload
  $SUDO systemctl enable "$SERVICE" >/dev/null 2>&1
  echo "  The server now starts with the computer (systemd service \"$SERVICE\")."
  echo "  Logs: journalctl -u $SERVICE -f"
  if [ -r /etc/noggit-server.env ] && grep -q NOGGIT_SERVER_PASSWORD /etc/noggit-server.env 2>/dev/null; then
    warn '/etc/noggit-server.env sets NOGGIT_SERVER_PASSWORD, which overrides the password set here. Remove that line to use this one.'
  fi
  if ask_yes_no '  Start (or restart) it now?'; then
    $SUDO systemctl restart "$SERVICE" && echo '  Started.'
  fi
else
  CFG_DIR="$BIN_DIR/ServerConfig"
  mkdir -p "$CFG_DIR" 2>/dev/null || die "Cannot write $CFG_DIR. Run with sudo, or answer yes to the last question."
  install -m 600 "$TMP/server.json" "$CFG_DIR/server.json"
  install -m 600 "$TMP/ops.json" "$CFG_DIR/ops.json"
  if [ "$HAVE_SYSTEMD" = 1 ] && [ -f "$UNIT_FILE" ]; then
    $SUDO systemctl disable --now "$SERVICE" >/dev/null 2>&1 && echo '  Removed the old start-with-the-computer service (its maps stay in '"$SERVICE_HOME"').'
  fi
fi

# ------------------------------------------------------------------ summary
title 'Done'
echo "Config written to $CFG_DIR"
summary="  server.json  port $PORT"
[ -n "$DOMAIN" ] && summary+=", domain $DOMAIN"
if [ -n "$PW_HASH" ]; then summary+=', password set (stored hashed)'; else summary+=', no password'; fi
echo "$summary"
echo "  ops.json     ${#OP_NAMES[@]} operator(s)"
if [ ${#NEW_NAMES[@]} -gt 0 ]; then
  echo
  printf '%sNew operator passkeys. Give each one to that person privately; they are stored only\n' "$c_warn"
  printf 'as hashes, so this is the only time they are shown:%s\n' "$c_off"
  for i in "${!NEW_NAMES[@]}"; do printf '  %-24s %s\n' "${NEW_NAMES[$i]}" "${NEW_KEYS[$i]}"; done
fi
echo
echo "Open TCP port $PORT in the firewall, e.g.: sudo ufw allow $PORT/tcp"
[ "$AUTOSTART" = 1 ] || echo "Start the server with: \"$BIN\""
