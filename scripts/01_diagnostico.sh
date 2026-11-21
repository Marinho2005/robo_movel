#!/usr/bin/env bash
set -e

# Diagnóstico somente leitura. Não instala, corrige ou altera nada.
printf '%s\n' '=== Sistema ==='
if [[ -r /etc/os-release ]]; then . /etc/os-release; printf 'Distribuição: %s %s (%s)\n' "${NAME:-?}" "${VERSION_ID:-?}" "${VERSION_CODENAME:-?}"; fi
printf 'Kernel: '; uname -srmo
printf 'Arquitetura: '; dpkg --print-architecture 2>/dev/null || uname -m
printf 'Memória: '; free -h | awk '/^Mem:/ {print $0}'
printf 'Disco (/): '; df -h / | awk 'NR==2 {print $0}'

printf '\n=== ROS 2 ===\n'
if command -v ros2 >/dev/null 2>&1; then
  printf 'ros2 no PATH: SIM (%s)\n' "$(command -v ros2)"
  printf 'ros-base instalado: '; dpkg-query -W -f='${Version}\n' ros-humble-ros-base 2>/dev/null || printf '%s\n' 'não encontrado'
else
  printf '%s\n' 'ros2 no PATH: NÃO'
fi
if [[ -d /opt/ros ]]; then printf 'Instalações em /opt/ros:\n'; find /opt/ros -mindepth 1 -maxdepth 1 -type d -printf '  %f\n' | sort; else printf '%s\n' 'Nenhuma instalação em /opt/ros'; fi
printf 'Pacotes ros-humble instalados:\n'
dpkg-query -W -f='  ${binary:Package}\t${Version}\n' 'ros-humble*' 2>/dev/null || true

printf '\n=== apt/dpkg ===\n'
if pgrep -af '(^|/)(apt|apt-get|dpkg)( |$)' >/dev/null; then pgrep -af '(^|/)(apt|apt-get|dpkg)( |$)' || true; else printf '%s\n' 'Nenhum processo apt/dpkg detectado.'; fi
if dpkg --audit 2>&1; then printf '%s\n' 'dpkg --audit: sem pendências.'; else printf '%s\n' 'dpkg --audit: há pendências (saída acima).'; fi

printf '\n=== Portas ===\n'
ss -lun 2>/dev/null | awk 'NR==1 || /:8888[[:space:]]/' || true
ss -ltn 2>/dev/null | awk 'NR==1 || /:9090[[:space:]]/' || true

printf '\n=== Rede ===\n'
ip -brief address 2>/dev/null || true
printf 'Interface padrão: '; ip route 2>/dev/null | awk '$1=="default" {print $5; exit}' || true
printf 'IP(s) IPv4: '; hostname -I 2>/dev/null || true

printf '\n=== Serial ===\n'
if id -nG "${USER}" 2>/dev/null | tr ' ' '\n' | grep -qx dialout; then printf '%s\n' 'Grupo dialout: SIM'; else printf '%s\n' 'Grupo dialout: NÃO'; fi
