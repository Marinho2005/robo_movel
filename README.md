# 🤖 Robô móvel — ESP32 clássico + Wi‑Fi

Firmware para controlar duas rodas por Wi‑Fi usando micro‑ROS e ler um sensor ultrassônico com a biblioteca NewPing.

## 📁 Firmware

Abra na Arduino IDE:

```text
firmware/esp32_motores_wifi/esp32_motores_wifi.ino
```

Antes do upload, preencha no início do arquivo:

```cpp
char wifi_ssid[] = "NOME_DA_REDE_2G4";
char wifi_password[] = "SENHA_DA_REDE";
char agent_ip[] = "IP_DO_COMPUTADOR";
const uint32_t agent_port = 8888;
```

O ESP32 e o computador precisam estar na mesma rede Wi‑Fi de 2,4 GHz. Descubra o IP do computador com `hostname -I`.

## 🔌 Ligações

### Motores — ponte H

| Motor | IN1 | IN2 |
|---|---:|---:|
| Esquerdo | GPIO 26 | GPIO 25 |
| Direito | GPIO 27 | GPIO 14 |

### Ultrassônico — somente leitura

| Sinal | GPIO |
|---|---:|
| TRIG | GPIO 33 |
| ECHO | GPIO 32 |

> ⚠️ Não ligue motores diretamente ao ESP32. Use uma ponte H e ligue o GND da fonte dos motores ao GND do ESP32. Se o ECHO do sensor for 5 V, use divisor de tensão ou conversor de nível antes do GPIO 32.

## 🧰 Configuração da Arduino IDE

- Placa: **ESP32 Dev Module**
- Upload Speed: `115200`
- Monitor Serial: `115200 baud`
- Bibliotecas: **NewPing** e **micro_ros_arduino**

Durante o upload, feche o Monitor Serial. Depois do upload, abra-o novamente.

## 🖥️ Tutorial usando o Terminator

Abra o Terminator:

```bash
terminator
```

Crie três painéis com `Ctrl+Shift+O` ou três abas. Use um comando em cada painel.

### Painel 1 — micro‑ROS Agent Wi‑Fi

```bash
env -u AMENT_PREFIX_PATH -u CMAKE_PREFIX_PATH -u COLCON_PREFIX_PATH \
bash -lc 'source /opt/ros/humble/setup.bash && \
source /home/victorius/robo_movel/.build/uros_ws/install/setup.bash && \
ros2 run micro_ros_agent micro_ros_agent udp4 --port 8888 -v4'
```

Deixe este painel aberto. Se aparecer `bind error` na porta `8888`, já existe um Agent rodando; não abra outro.

### Painel 2 — rosbridge

```bash
env -u AMENT_PREFIX_PATH -u CMAKE_PREFIX_PATH -u COLCON_PREFIX_PATH \
bash -lc 'source /opt/ros/humble/setup.bash && \
source /home/victorius/esp32_ros/ros2_ws/install/setup.bash && \
ros2 launch rosbridge_server rosbridge_websocket_launch.xml'
```

O rosbridge fica disponível em `ws://localhost:9090`.

### Painel 3 — servidor web

```bash
python3 -m http.server 8080 --directory /home/victorius/robo_movel/web
```

Abra o site em:

```text
http://localhost:8080/
```

## 📡 Tópicos ROS 2

### Movimento

```text
/cmd_vel  geometry_msgs/msg/Twist
```

As curvas usam o modo arco:

- direita: roda esquerda para frente e roda direita parada;
- esquerda: roda direita para frente e roda esquerda parada.

Os motores param automaticamente após 800 ms sem novo comando.

### Distância

```text
/ultrasonic/distance_cm  std_msgs/msg/Float32
```

Para acompanhar a leitura:

```bash
env -u AMENT_PREFIX_PATH -u CMAKE_PREFIX_PATH -u COLCON_PREFIX_PATH \
bash -lc 'source /opt/ros/humble/setup.bash && \
source /home/victorius/esp32_ros/ros2_ws/install/setup.bash && \
ros2 topic echo /ultrasonic/distance_cm std_msgs/msg/Float32'
```

O valor `0.0` significa que não houve eco dentro do alcance configurado.

## 🔎 Diagnóstico pela serial

No Monitor Serial, a sequência esperada é:

```text
[WIFI] Conectado. IP=...
[WIFI] Transporte micro-ROS configurado.
[ROS] Node conectado e /cmd_vel pronto.
```

Se o Wi‑Fi conectar, mas o Agent não responder, confira o IP em `agent_ip`, a porta `8888` e se o computador e o ESP32 estão na mesma rede.
