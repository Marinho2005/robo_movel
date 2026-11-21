#!/usr/bin/env bash
set -e

# Instalação idempotente. Não remove locks nem altera firewall/grupos.
export DEBIAN_FRONTEND=noninteractive
if pgrep -af '(^|/)(apt|apt-get|dpkg)( |$)' >/dev/null; then
  printf '%s\n' 'ERRO: apt/dpkg já está em uso. Aguarde e execute novamente; nenhum lock foi removido.' >&2
  exit 1
fi

sudo locale-gen en_US en_US.UTF-8 pt_BR.UTF-8
sudo update-locale LANG=en_US.UTF-8 LC_ALL=en_US.UTF-8
sudo apt-get update
sudo apt-get install -y curl ca-certificates software-properties-common
sudo add-apt-repository --yes universe

codename=''
. /etc/os-release
codename="${VERSION_CODENAME:-}"
if [[ "${codename}" != jammy ]]; then printf 'ERRO: este roteiro exige Ubuntu Jammy; detectado: %s\n' "${codename:-desconhecido}" >&2; exit 1; fi

# Obtém a versão da última release do repositório oficial ros-infrastructure/ros-apt-source.
asset_url="$(curl -fsSL https://api.github.com/repos/ros-infrastructure/ros-apt-source/releases/latest | sed -n 's/.*"browser_download_url": "\([^"]*_'"${codename}"'_all\.deb\)".*/\1/p' | head -n1)"
if [[ -z "${asset_url}" ]]; then printf '%s\n' 'ERRO: não foi possível descobrir o .deb mais recente de ros2-apt-source.' >&2; exit 1; fi
tmp_deb="$(mktemp --suffix=.deb)"
trap 'rm -f "${tmp_deb}"' EXIT
curl -fL "${asset_url}" -o "${tmp_deb}"
sudo apt-get install -y "${tmp_deb}"
sudo apt-get update

packages=(ros-humble-ros-base ros-dev-tools ros-humble-rosbridge-suite ros-humble-micro-ros-agent ros-humble-demo-nodes-cpp)
if ! apt-cache show ros-humble-micro-ros-agent >/dev/null 2>&1; then
  printf '%s\n' 'AVISO: ros-humble-micro-ros-agent não está disponível no apt deste sistema.'
  printf '%s\n' 'O caminho alternativo (micro_ros_setup) está descrito no README; nada será compilado automaticamente.'
  packages=(ros-humble-ros-base ros-dev-tools ros-humble-rosbridge-suite ros-humble-demo-nodes-cpp)
fi
sudo apt-get install -y "${packages[@]}"

ros_source='source /opt/ros/humble/setup.bash'
ros_domain='export ROS_DOMAIN_ID=0'
grep -qxF "${ros_source}" "${HOME}/.bashrc" || printf '%s\n' "${ros_source}" >> "${HOME}/.bashrc"
grep -qxF "${ros_domain}" "${HOME}/.bashrc" || printf '%s\n' "${ros_domain}" >> "${HOME}/.bashrc"
printf '%s\n' 'Instalação concluída. Abra um novo terminal ou execute: source ~/.bashrc'
