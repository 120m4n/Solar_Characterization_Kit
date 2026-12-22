#!/bin/bash
# Busca la placa del kit en la red local (macOS) e imprime su URL.
# Uso: tools/find_board.sh              prueba powermeter.local y, si no, barre tu red
#      tools/find_board.sh 192.168.1    barre solo esa red
# Barre únicamente redes tuyas o donde tengas permiso.
# ponytail: asume redes /24 (la de un iPhone queda incluida); con otra máscara, pasa los prefijos a mano.
export PORT=${PORT:-80}

# Imprime la IP si el host responde a /api/diag como la placa.
probe() {
  local r
  r=$(curl -4 -s --noproxy '*' --connect-timeout "${2:-1}" -m 4 -w '\n%{remote_ip}' "http://$1:$PORT/api/diag") || return 0
  case "$r" in *'"fw"'*'"scan"'*) echo "${r##*$'\n'}" ;; esac
}
export -f probe

found() { for ip in $1; do echo "Placa encontrada: http://$ip$([ "$PORT" = 80 ] || echo ":$PORT")/"; done; exit 0; }

prefixes="$*"
if [ -z "$prefixes" ]; then
  ip=$(probe powermeter.local 3)
  [ -n "$ip" ] && found "$ip"
  prefixes=$(ifconfig | awk '/inet /{print $2}' | grep -v -e '^127\.' -e '^169\.254\.' | cut -d. -f1-3 | sort -u)
  [ -z "$prefixes" ] && { echo "No hay ninguna red conectada." >&2; exit 1; }
fi

for p in $prefixes; do
  echo "Buscando en $p.1-254..." >&2
  ips=$(seq 1 254 | sed "s/^/$p./" | xargs -P 64 -n 1 bash -c 'probe "$0"')
  [ -n "$ips" ] && found "$ips"
done

echo "No se encontró la placa. Comprueba que esté encendida, en la misma WiFi (2,4 GHz) y que PowerMeter-Setup no esté activo." >&2

# Qué otros equipos se ven en esas redes (sin contar este equipo ni la puerta de enlace).
gw=$(route -n get default 2>/dev/null | awk '/gateway/{print $2}')
for p in $prefixes; do
  others=$(arp -an | grep -F "($p." | grep -v -e incomplete -e 'ff:ff:ff:ff:ff:ff' -e permanent | awk -F'[()]' '{print $2}' | grep -v -x -F "$gw" | tr '\n' ' ')
  echo "Otros equipos visibles en $p.x: ${others:-ninguno}" >&2
done

# El permiso de Red local solo se menciona si de verdad parece bloqueado: macOS corta la conexión con "No route to host".
if [ -n "$gw" ] && curl -4 -sv --noproxy '*' --connect-timeout 2 -m 3 -o /dev/null "http://$gw/" 2>&1 | grep -q "No route to host"; then
  echo "La terminal no puede acceder a tu red: dale permiso en Ajustes del Sistema > Privacidad y seguridad > Red local." >&2
fi
exit 1
