#!/bin/bash

SCRIPT_DIR="$(dirname "$(realpath "$0")")"

set -a
source "$SCRIPT_DIR/collector.env"
set +a

SWITCH_SOURCE_FILE="$SCRIPT_DIR/../input/ip.txt"

DATE=$(date +%F)

HOUR=$(date +%H)
MIN=$(date +%M)
CURRENT_TIME=$((10#$HOUR * 100 + 10#$MIN))

TURN=""
SHIFT=""

if (( CURRENT_TIME >= 700 && CURRENT_TIME < 850 )); then
    TURN="manha"
    SHIFT="M12"
elif (( CURRENT_TIME >= 850 && CURRENT_TIME < 1050 )); then
    TURN="manha"
    SHIFT="M34"
elif (( CURRENT_TIME >= 1050 && CURRENT_TIME < 1250 )); then
    TURN="manha"
    SHIFT="M56"
elif (( CURRENT_TIME >= 1300 && CURRENT_TIME < 1450 )); then
    TURN="tarde"
    SHIFT="T12"
elif (( CURRENT_TIME >= 1450 && CURRENT_TIME < 1650 )); then
    TURN="tarde"
    SHIFT="T34"
elif (( CURRENT_TIME >= 1650 && CURRENT_TIME < 1850 )); then
    TURN="tarde"
    SHIFT="T56"
elif (( CURRENT_TIME >= 1900 && CURRENT_TIME < 2030 )); then
    TURN="noite"
    SHIFT="N12"
elif (( CURRENT_TIME >= 2030 && CURRENT_TIME < 2300 )); then
    TURN="noite"
    SHIFT="N34"
else
    TURN="extra"
    SHIFT="MANUAL"
fi

OUTPUT_DIR="$SCRIPT_DIR/../output/logs/$DATE/$TURN/$SHIFT"

mkdir -p "$OUTPUT_DIR"

OUTPUT_FILE="$OUTPUT_DIR/coleta.txt"
> "$OUTPUT_FILE"

# Limite máximo de coletas simultâneas (ajuste de acordo com a capacidade da rede)
MAX_PARALLEL=2

collect_host() {
    local HOST="$1"
    local V2_COMM="$2"
    local V3_USER="$3"
    local V3_LEVEL="$4"
    local V3_AUTH_PROTO="$5"
    local V3_AUTH_PASS="$6"
    local V3_PRIV_PROTO="$7"
    local V3_PRIV_PASS="$8"

    local TMPFILE="$OUTPUT_DIR/${HOST}_tmp.txt"

    {
        echo "===== $HOST ====="

        DESCR=$(snmpwalk \
            -v2c \
            -c "$V2_COMM" \
            -t 10 -r 2 \
            -Oqv \
            "$HOST" \
            IF-MIB::ifDescr 2>/dev/null
        )

        local V2_EXIT_CODE=$?

        if [ $V2_EXIT_CODE -ne 0 ] || [ -z "$DESCR" ] || ! echo "$DESCR" | grep -q .; then

            DESCR=$(snmpwalk \
                -v3 \
                -l "$V3_LEVEL" \
                -u "$V3_USER" \
                -a "$V3_AUTH_PROTO" \
                -A "$V3_AUTH_PASS" \
                -x "$V3_PRIV_PROTO" \
                -X "$V3_PRIV_PASS" \
                -t 10 -r 2 \
                -Oqv \
                "$HOST" \
                IF-MIB::ifDescr 2>/dev/null
            )

            STATUS=$(snmpwalk \
                -v3 \
                -l "$V3_LEVEL" \
                -u "$V3_USER" \
                -a "$V3_AUTH_PROTO" \
                -A "$V3_AUTH_PASS" \
                -x "$V3_PRIV_PROTO" \
                -X "$V3_PRIV_PASS" \
                -t 10 -r 2 \
                -Oqv \
                "$HOST" \
                IF-MIB::ifOperStatus 2>/dev/null
            )

        else
            STATUS=$(snmpwalk \
                -v2c \
                -c "$V2_COMM" \
                -t 10 -r 2 \
                -Oqv \
                "$HOST" \
                IF-MIB::ifOperStatus 2>/dev/null
            )
        fi

        if [ -z "$DESCR" ] || [ -z "$STATUS" ]; then
            echo "[ERRO] Não foi possível consultar $HOST"
            echo
            return
        fi

        paste <(echo "$DESCR") <(echo "$STATUS") | while read -r iface status; do
            [[ -z "$iface" ]] && continue
            echo "[$status] $iface"
        done

        echo

    } > "$TMPFILE"
}

echo "Iniciando coleta com $MAX_PARALLEL workers..."
echo "Turno: $TURN"
echo "Faixa: $SHIFT"
echo

while read -r HOST; do
    [ -z "$HOST" ] && continue

    collect_host \
        "$HOST" \
        "$SNMP_V2_COMMUNITY" \
        "$SNMP_V3_USER" \
        "$SNMP_V3_LEVEL" \
        "$SNMP_V3_AUTH_PROTO" \
        "$SNMP_V3_AUTH_PASS" \
        "$SNMP_V3_PRIV_PROTO" \
        "$SNMP_V3_PRIV_PASS" &

    while (( $(jobs -r | wc -l) >= MAX_PARALLEL )); do
        sleep 0.5
    done

done < "$SWITCH_SOURCE_FILE"

wait

echo "Coleta iniciada em $(date)" > "$OUTPUT_FILE"
echo "Turno: $TURN" >> "$OUTPUT_FILE"
echo "Faixa: $SHIFT" >> "$OUTPUT_FILE"
echo >> "$OUTPUT_FILE"

for tmp in "$OUTPUT_DIR"/*_tmp.txt; do
    if [ -f "$tmp" ]; then
        cat "$tmp" >> "$OUTPUT_FILE"
        rm -f "$tmp"
    fi
done

echo "Coleta finalizada em $(date)" >> "$OUTPUT_FILE"

echo
echo "Sucesso! Log final compilado em:"
echo "$OUTPUT_FILE"
