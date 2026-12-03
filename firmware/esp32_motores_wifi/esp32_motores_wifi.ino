// Baseado no exemplo de Miguel Ángel González Santamarta
// Adaptado e modificado por Victor Marinho B da S Lima
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#include "WiFi.h"
#include <NewPing.h>
#include <micro_ros_arduino.h>

#include <rcl/error_handling.h>
#include <rcl/rcl.h>
#include <rclc/executor.h>
#include <rclc/rclc.h>
#include <rclc_parameter/rclc_parameter.h>
#include <rmw_microros/rmw_microros.h>

#include <geometry_msgs/msg/twist.h>
#include <std_msgs/msg/float32.h>

// Macros for error handling and task execution
#define RCCHECK(fn)                                                            \
  {                                                                            \
    rcl_ret_t temp_rc = fn;                                                    \
    if ((temp_rc != RCL_RET_OK)) {                                             \
      return false;                                                            \
    }                                                                          \
  }

#define EXECUTE_EVERY_N_MS(MS, X)                                              \
  do {                                                                         \
    static volatile int64_t init = -1;                                         \
    if (init == -1) {                                                          \
      init = uxr_millis();                                                     \
    }                                                                          \
    if (uxr_millis() - init > MS) {                                            \
      X;                                                                       \
      init = uxr_millis();                                                     \
    }                                                                          \
  } while (0)

// Motor driver pins (IN1/IN2 for each H-bridge channel).
#define LEFT_MOTOR_IN1 26
#define LEFT_MOTOR_IN2 25
#define RIGHT_MOTOR_IN1 27
#define RIGHT_MOTOR_IN2 14
#define ULTRASONIC_TRIG_PIN 33
#define ULTRASONIC_ECHO_PIN 32
#define ULTRASONIC_MAX_DISTANCE_CM 400
#define CMD_TIMEOUT_MS 800

// Preencha antes do upload. Use uma rede Wi-Fi de 2,4 GHz.
char wifi_ssid[] = "NOME_DA_REDE_2G4";
char wifi_password[] = "SENHA_DA_REDE";
char agent_ip[] = "10.128.83.6";
const uint32_t agent_port = 8888;

// Global variables and micro-ROS entities
rcl_allocator_t allocator;
rclc_support_t support;
rcl_node_t node;
rclc_parameter_server_t param_server;
rclc_executor_t executor;

rcl_subscription_t cmd_vel_subscription;
rcl_publisher_t ultrasonic_publisher;
rcl_timer_t ultrasonic_timer;
geometry_msgs__msg__Twist cmd_vel_msg;
std_msgs__msg__Float32 ultrasonic_msg;
uint32_t last_cmd_ms = 0;
uint32_t last_debug_ms = 0;
bool wifi_ready = false;
NewPing sonar(ULTRASONIC_TRIG_PIN, ULTRASONIC_ECHO_PIN,
             ULTRASONIC_MAX_DISTANCE_CM);

// Define possible states for the micro-ROS connection
enum states {
  WAITING_AGENT,
  AGENT_AVAILABLE,
  AGENT_CONNECTED,
  AGENT_DISCONNECTED
} state;

void stop_motors() {
  digitalWrite(LEFT_MOTOR_IN1, LOW); digitalWrite(LEFT_MOTOR_IN2, LOW);
  digitalWrite(RIGHT_MOTOR_IN1, LOW); digitalWrite(RIGHT_MOTOR_IN2, LOW);
}

void set_motor(int in1, int in2, float value) {
  if (value > 0.1f) { digitalWrite(in1, HIGH); digitalWrite(in2, LOW); }
  else if (value < -0.1f) { digitalWrite(in1, LOW); digitalWrite(in2, HIGH); }
  else { digitalWrite(in1, LOW); digitalWrite(in2, LOW); }
}

void cmd_vel_callback(const void *msg) {
  const auto *cmd = (const geometry_msgs__msg__Twist *)msg;
  float left = cmd->linear.x - cmd->angular.z;
  float right = cmd->linear.x + cmd->angular.z;
  set_motor(LEFT_MOTOR_IN1, LEFT_MOTOR_IN2, left);
  set_motor(RIGHT_MOTOR_IN1, RIGHT_MOTOR_IN2, right);
  last_cmd_ms = millis();
  Serial.printf("[CMD] linear=%.2f angular=%.2f -> esquerda=%.2f direita=%.2f\n",
                cmd->linear.x, cmd->angular.z, left, right);
}

void print_debug_status(const char *state_name) {
  if (millis() - last_debug_ms < 2000) return;
  last_debug_ms = millis();
  Serial.printf("[STATUS] %s | WiFi=%s | IP=%s | RSSI=%d | Agent=%s:%lu\n",
                state_name,
                WiFi.status() == WL_CONNECTED ? "conectado" : "desconectado",
                WiFi.localIP().toString().c_str(), WiFi.RSSI(), agent_ip,
                (unsigned long)agent_port);
}

bool connect_wifi() {
  Serial.printf("[WIFI] Conectando em '%s'", wifi_ssid);
  WiFi.begin(wifi_ssid, wifi_password);
  uint32_t started = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - started < 20000) {
    Serial.print(".");
    delay(500);
  }
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.printf("[WIFI] Falha. status=%d. Confira SSID, senha e rede 2.4 GHz.\n",
                  WiFi.status());
    return false;
  }
  Serial.printf("[WIFI] Conectado. IP=%s RSSI=%d dBm\n",
                WiFi.localIP().toString().c_str(), WiFi.RSSI());
  return true;
}

void ultrasonic_timer_callback(rcl_timer_t *timer, int64_t last_call_time) {
  (void)last_call_time;
  if (timer == NULL) return;
  // NewPing retorna 0 quando não recebe eco dentro do limite configurado.
  ultrasonic_msg.data = sonar.ping_cm();
  rcl_publish(&ultrasonic_publisher, &ultrasonic_msg, NULL);
}

// Initialize micro-ROS entities
bool create_entities() {
  Serial.println("[ROS] Agent encontrado; criando node e assinatura /cmd_vel...");
  allocator = rcl_get_default_allocator();

  // Initialize support and node
  RCCHECK(rclc_support_init(&support, 0, NULL, &allocator));
  RCCHECK(rclc_node_init_default(&node, "esp32_node", "", &support));

  // Initialize parameter server
  RCCHECK(rclc_parameter_server_init_default(&param_server, &node));

  // Motor command topic used by the web UI.
  RCCHECK(rclc_subscription_init_default(
      &cmd_vel_subscription, &node,
      ROSIDL_GET_MSG_TYPE_SUPPORT(geometry_msgs, msg, Twist),
      "/cmd_vel"));

  RCCHECK(rclc_publisher_init_default(
      &ultrasonic_publisher, &node,
      ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Float32),
      "/ultrasonic/distance_cm"));

  RCCHECK(rclc_timer_init_default(
      &ultrasonic_timer, &support,
      RCL_MS_TO_NS(100), ultrasonic_timer_callback));

  // Initialize executor
  executor = rclc_executor_get_zero_initialized_executor();
  RCCHECK(rclc_executor_init(&executor, &support.context,
                             RCLC_EXECUTOR_PARAMETER_SERVER_HANDLES + 2,
                             &allocator));
  RCCHECK(rclc_executor_add_parameter_server(&executor, &param_server, NULL));
  RCCHECK(rclc_executor_add_subscription(
      &executor, &cmd_vel_subscription, &cmd_vel_msg,
      &cmd_vel_callback, ON_NEW_DATA));
  RCCHECK(rclc_executor_add_timer(&executor, &ultrasonic_timer));

  Serial.println("[ROS] Node conectado e /cmd_vel pronto.");
  return true;
}

// Destroy micro-ROS entities
void destroy_entities() {
  rmw_context_t *rmw_context = rcl_context_get_rmw_context(&support.context);
  (void)rmw_uros_set_context_entity_destroy_session_timeout(rmw_context, 0);

  rcl_subscription_fini(&cmd_vel_subscription, &node);
  rcl_publisher_fini(&ultrasonic_publisher, &node);
  rcl_timer_fini(&ultrasonic_timer);
  rclc_parameter_server_fini(&param_server, &node);
  rclc_executor_fini(&executor);
  rcl_node_fini(&node);
  rclc_support_fini(&support);

  stop_motors();
}

// Arduino setup function
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n[BOOT] Robo movel ESP32 iniciando...");
  Serial.printf("[CONFIG] WiFi SSID=%s | Agent=%s:%lu\n", wifi_ssid, agent_ip,
                (unsigned long)agent_port);
  pinMode(LEFT_MOTOR_IN1, OUTPUT); pinMode(LEFT_MOTOR_IN2, OUTPUT);
  pinMode(RIGHT_MOTOR_IN1, OUTPUT); pinMode(RIGHT_MOTOR_IN2, OUTPUT);
  stop_motors();

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.disconnect();
  wifi_ready = connect_wifi();
  if (wifi_ready) {
    set_microros_wifi_transports(wifi_ssid, wifi_password, agent_ip,
                                 agent_port);
    Serial.println("[WIFI] Transporte micro-ROS configurado.");
  } else {
    Serial.println("[WIFI] Transporte nao iniciado; nova tentativa em 5 segundos.");
  }
  state = WAITING_AGENT;
}

// Arduino loop function
void loop() {
  if (!wifi_ready) {
    static uint32_t last_wifi_retry = 0;
    if (millis() - last_wifi_retry >= 5000) {
      last_wifi_retry = millis();
      wifi_ready = connect_wifi();
      if (wifi_ready) {
        set_microros_wifi_transports(wifi_ssid, wifi_password, agent_ip,
                                     agent_port);
        Serial.println("[WIFI] Transporte micro-ROS configurado.");
      }
    }
    return;
  }
  switch (state) {
  case WAITING_AGENT:
    print_debug_status("aguardando Agent");
    // Check if the micro-ROS agent is available every 500 ms
    EXECUTE_EVERY_N_MS(500, state = (RMW_RET_OK == rmw_uros_ping_agent(100, 1))
                                        ? AGENT_AVAILABLE
                                        : WAITING_AGENT;);
    break;
  case AGENT_AVAILABLE:
    print_debug_status("Agent respondeu");
    // Attempt to create entities when the agent is available
    state = (true == create_entities()) ? AGENT_CONNECTED : WAITING_AGENT;
    if (state == WAITING_AGENT) {
      destroy_entities();
    }
    break;
  case AGENT_CONNECTED:
    print_debug_status("conectado");
    // Maintain connection and spin executor
    EXECUTE_EVERY_N_MS(200, state = (RMW_RET_OK == rmw_uros_ping_agent(100, 1))
                                        ? AGENT_CONNECTED
                                        : AGENT_DISCONNECTED;);
    if (state == AGENT_CONNECTED) {
      if (millis() - last_cmd_ms > CMD_TIMEOUT_MS) stop_motors();
      rclc_executor_spin_some(&executor, RCL_MS_TO_NS(10));
    }
    break;
  case AGENT_DISCONNECTED:
    // Destroy entities and return to waiting state
    destroy_entities();
    state = WAITING_AGENT;
    break;
  default:
    break;
  }
}
