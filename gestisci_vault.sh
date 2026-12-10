#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"
VAULT_DIR="$HOME/.local/share/opensimwheel_vault"
mkdir -p "$VAULT_DIR"

case "${1:-restore}" in
    seal)
        echo "=== SIGILLO GOLDEN VAULT OPENSIMWHEEL ==="
        read -r -s -p "Crea il tuo PIN segreto per sigillare il bridge: " PIN1; echo ""
        read -r -s -p "Conferma il tuo PIN: " PIN2; echo ""
        [ "$PIN1" = "$PIN2" ] && [ -n "$PIN1" ] || { echo "[ERRORE] PIN non coincidenti o vuoti."; exit 1; }
        find cpp/src cpp/include scripts web avvia_cpp.sh -type f | sort | xargs sha256sum > "$VAULT_DIR/golden.sha256"
        tar -czf - cpp/src cpp/include scripts web avvia_cpp.sh | openssl enc -aes-256-cbc -pbkdf2 -salt -pass pass:"$PIN1" -out "$VAULT_DIR/golden.tar.gz.enc"
        echo "[OK] Golden Vault sigillato e crittografato con il tuo PIN in $VAULT_DIR!"
        ;;
    restore)
        [ -f "$VAULT_DIR/golden.tar.gz.enc" ] || { echo "[ERRORE] Nessun Golden Vault trovato."; exit 1; }
        echo "=== RIPRISTINO DA GOLDEN VAULT ==="
        read -r -s -p "Inserisci il tuo PIN segreto per autorizzare il ripristino: " PIN; echo ""
        TMP_TAR=$(mktemp)
        if openssl enc -d -aes-256-cbc -pbkdf2 -pass pass:"$PIN" -in "$VAULT_DIR/golden.tar.gz.enc" -out "$TMP_TAR" 2>/dev/null; then
            tar -xzf "$TMP_TAR" -C .
            rm -f "$TMP_TAR"
            cmake --build cpp/build -j$(nproc)
            cp -rf web/* cpp/build/web/
            [ -x ./scripts/setup_lmu_proton.sh ] && ./scripts/setup_lmu_proton.sh || true
            echo "[OK] Bridge ripristinato al 100% allo stato originale sigillato!"
        else
            rm -f "$TMP_TAR"
            echo "[NEGATO] PIN errato! Nessuna modifica effettuata."
            exit 1
        fi
        ;;
    *)
        echo "Uso: ./gestisci_vault.sh [seal|restore]"
        ;;
esac
