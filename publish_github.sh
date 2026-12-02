#!/usr/bin/env bash
set -euo pipefail

REPO_NAME="${1:-MasterAutomation}"
VISIBILITY="${2:---private}"

echo "Creando repositorio '$REPO_NAME' ($VISIBILITY) y subiendo rama main..."
gh repo create "$REPO_NAME" "$VISIBILITY" --source=. --remote=origin --push

echo "Esperando a que arranque el workflow de Windows..."
sleep 5
RUN_ID=$(gh run list --workflow=build-windows.yml --limit 1 --json databaseId -q '.[0].databaseId')
echo "Workflow lanzado (ID: $RUN_ID). Puedes seguirlo con:"
echo "  gh run watch $RUN_ID"
echo "Al terminar, el instalador .exe estará en Releases:"
gh repo view --json url -q '.url + "/releases"'
