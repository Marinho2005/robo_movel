#!/usr/bin/env bash
set -e

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
export ROS_LOG_DIR="${TMPDIR:-/tmp}/teste-esp32s3-ros-log"
mkdir -p "${ROS_LOG_DIR}"
if [[ -f /opt/ros/humble/setup.bash ]]; then . /opt/ros/humble/setup.bash; else printf '%s\n' 'ERRO: /opt/ros/humble/setup.bash não encontrado.' >&2; exit 1; fi
if [[ -f "${project_root}/.build/uros_ws/install/local_setup.bash" ]]; then
  . "${project_root}/.build/uros_ws/install/local_setup.bash"
else
  printf '%s\n' 'ERRO: Agent local não compilado em .build/uros_ws/install.' >&2
  exit 1
fi
if ! command -v ros2 >/dev/null 2>&1; then printf '%s\n' 'ERRO: ros2 não está no PATH.' >&2; exit 1; fi

agent_pid=''; rosbridge_pid=''
cleanup() {
  trap - INT TERM EXIT
  [[ -n "${rosbridge_pid}" ]] && kill "${rosbridge_pid}" 2>/dev/null || true
  [[ -n "${agent_pid}" ]] && kill "${agent_pid}" 2>/dev/null || true
  wait 2>/dev/null || true
}
trap cleanup INT TERM EXIT

ros2 run micro_ros_agent micro_ros_agent udp4 --port 8888 & agent_pid=$!
ros2 launch rosbridge_server rosbridge_websocket_launch.xml & rosbridge_pid=$!
sleep 2
pc_ip="$(hostname -I 2>/dev/null | awk '{print $1}')"
printf '\nAgent UDP: 8888 (PID %s)\nrosbridge WebSocket: ws://%s:9090 (PID %s)\n' "${agent_pid}" "${pc_ip:-IP_DO_PC}" "${rosbridge_pid}"
printf 'Firmware: configure agent_ip com %s\n' "${pc_ip:-IP_DO_PC}"
printf 'Site: cd web && python3 -m http.server 8080; abra http://%s:8080\n' "${pc_ip:-IP_DO_PC}"
printf '%s\n' 'Pressione Ctrl+C para encerrar Agent e rosbridge.'
wait -n "${agent_pid}" "${rosbridge_pid}"
