#!/bin/bash
# El módulo red: partidas de verdad entre varios procesos, en este mismo aparato
LINCE="$(cd "$(dirname "${1:-./lince}")" && pwd)/$(basename "${1:-./lince}")"
DIR="$(cd "$(dirname "$0")" && pwd)"
T="$(mktemp -d)"
trap 'kill $SALA 2>/dev/null; rm -rf "$T"' EXIT
P=$((20000 + RANDOM % 20000))
fallos=0
igual() { if [ "$2" = "$3" ]; then echo "  ✅ $1"; else echo "  ❌ $1. Esperaba:"; echo "$2" | sed 's/^/      /'; echo "     y salió:"; echo "$3" | sed 's/^/      /'; fallos=$((fallos+1)); fi; }
sala() { "$LINCE" "$DIR/sala.lince" "$P" > "$T/sala.txt" 2>&1 & SALA=$!; for _ in $(seq 50); do grep -q estado "$T/sala.txt" && break; sleep 0.1; done; }
uno() { timeout 20 "$LINCE" "$DIR/unido.lince" "$P" "$@" 2>&1 | tr -d '\r'; }
echo "🐆 Red"
sala
igual "buscar partidas en la red, y unirse" $'sala La de Ana 1/3\notro juego 0\nsoy 2 conectado' "$(uno Beto buscar)"
igual "mensajes grandes de ida y vuelta, y lo que no se puede enviar" $'soy 2 conectado\nenviado verdadero\neco 1 verdadero\ngrande: error\nfunción: error' "$(uno Beto eco)"
igual "otro juego no entra" "no: es otro juego, u otra versión de este" "$(uno Caro otro)"
uno Dani charla > "$T/dani.txt" & DANI=$!
eva="$(uno Eva charla | tail -1)"; wait $DANI
igual "dos jugadores hablan entre ellos" "hola de Dani / hola de Eva" "${eva#*: } / $(tail -1 "$T/dani.txt" | sed 's/^[^:]*: //')"
igual "expulsar" $'soy 2 conectado\nfuera: te han sacado de la partida' "$(uno Fito echado)"
igual "la partida se cierra" $'soy 2 conectado\nfuera: quien creó la partida la ha cerrado' "$(uno Gema acaba)"
wait $SALA
igual "quien la creó ve entrar y salir a todos" "estado anfitrion yo 1 / 6 entran / 5 salen / cerrada desconectado" \
    "$(tr -d '\r' < "$T/sala.txt" | head -1) / $(grep -c '^entra' "$T/sala.txt") entran / $(grep -c '^sale' "$T/sala.txt") salen / $(tr -d '\r' < "$T/sala.txt" | tail -1)"
igual "sin partida, no se queda esperando" "no: no hay ninguna partida en esa dirección" "$(uno Hugo nadie)"
sala
python3 "$DIR/ataques.py" "$P" || fallos=$((fallos+1))
wait $SALA; codigo=$?
igual "la partida atacada acaba bien" "0 cerrada desconectado" "$codigo $(tr -d '\r' < "$T/sala.txt" | tail -1)"
[ "$fallos" -eq 0 ] && echo "✅ Red: todo correcto" || echo "❌ Red: $fallos fallo(s)"
exit "$fallos"
