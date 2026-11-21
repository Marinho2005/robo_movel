#!/usr/bin/env bash
set -e

if [[ -f /opt/ros/humble/setup.bash ]]; then . /opt/ros/humble/setup.bash; fi
export ROS_LOG_DIR="${TMPDIR:-/tmp}/teste-esp32s3-ros-log"
mkdir -p "${ROS_LOG_DIR}"
pass=0; fail=0
run_test() { local name="$1"; shift; printf '\n[TESTE] %s\n' "${name}"; if "$@"; then printf '[OK] %s\n' "${name}"; pass=$((pass+1)); else printf '[FALHOU] %s\n' "${name}"; fail=$((fail+1)); fi; }

run_test 'ros2 --help' ros2 --help >/dev/null
run_test 'micro-ROS Agent disponível' ros2 run micro_ros_agent micro_ros_agent --help >/dev/null
run_test 'launch do rosbridge disponível' ros2 launch rosbridge_server rosbridge_websocket_launch.xml --show-args >/dev/null

talker_log="$(mktemp)"; listener_log="$(mktemp)"
cleanup() { rm -f "${talker_log}" "${listener_log}"; [[ -n "${talker_pid:-}" ]] && kill "${talker_pid}" 2>/dev/null || true; }
trap cleanup EXIT
ros2 run demo_nodes_cpp talker >"${talker_log}" 2>&1 & talker_pid=$!
ros2 run demo_nodes_cpp listener >"${listener_log}" 2>&1 & listener_pid=$!
sleep 5
if grep -q 'I heard' "${listener_log}"; then printf '[OK] talker/listener trocaram mensagens\n'; pass=$((pass+1)); else printf '[FALHOU] talker/listener não confirmaram mensagens\n'; cat "${listener_log}"; fail=$((fail+1)); fi
kill "${listener_pid}" 2>/dev/null || true

printf '\n=== Resumo: %d OK, %d FALHOU ===\n' "${pass}" "${fail}"
[[ "${fail}" -eq 0 ]]
