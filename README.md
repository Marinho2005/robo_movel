# Robo Móvel — ESP32-S3 + micro-ROS

Projeto de base para controlar um robô móvel com ESP32-S3, micro-ROS, ROS 2 Humble e uma interface web.

## Arquitetura

```text
ESP32-S3 ← USB/serial → micro-ROS Agent ← ROS 2 → rosbridge ← WebSocket ← Site
```

O firmware funcional assina o tópico:

```text
/led_color   esp32_msgs/msg/Color
```

A página web publica as cores diretamente nesse tópico. O serviço `/set_led_color` permanece disponível para testes, mas não é usado pelo site porque serviços aguardam uma resposta e introduzem latência.

## Requisitos

- Ubuntu/Kubuntu com ROS 2 Humble;
- Arduino IDE 2.x;
- pacote `esp32 by Espressif Systems`;
- placa ESP32-S3 selecionada corretamente;
- biblioteca `micro_ros_arduino` configurada para ESP32-S3;
- pacote ROS 2 `rosbridge_server`;
- ESP32 conectada em `/dev/ttyUSB0`.

## Firmware

Abra na Arduino IDE:

```text
firmware/esp32_ros_led_topic/esp32_ros_led_topic.ino
```

O sketch recebe cores pelo tópico `/led_color`, controla o NeoPixel no GPIO 48, mantém o serviço `/set_led_color` para testes e não executa a varredura Wi-Fi bloqueante do projeto upstream.

Depois do upload, feche o Monitor Serial antes de iniciar o Agent: a porta serial só pode ser usada por um processo por vez.

## Iniciar o micro-ROS Agent

A partir da raiz do projeto:

```bash
cd /home/victorius/robo_movel
env -u AMENT_PREFIX_PATH -u CMAKE_PREFIX_PATH -u COLCON_PREFIX_PATH \
bash -lc 'source /opt/ros/humble/setup.bash && \
source /home/victorius/robo_movel/.build/uros_ws/install/local_setup.bash && \
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -v4'
```

A conexão está pronta quando aparecer `session established` e `participant created`.

## Iniciar o rosbridge

Em outro terminal:

```bash
env -u AMENT_PREFIX_PATH -u CMAKE_PREFIX_PATH -u COLCON_PREFIX_PATH \
bash -lc 'source /opt/ros/humble/setup.bash && \
source /home/victorius/esp32_ros/ros2_ws/install/local_setup.bash && \
ros2 launch rosbridge_server rosbridge_websocket_launch.xml'
```

O rosbridge ficará disponível em `ws://IP_DO_PC:9090`.

## Iniciar o site

```bash
cd /home/victorius/robo_movel
python3 -m http.server 8080 --directory web
```

Descubra o IP do computador com `hostname -I` e abra `http://IP_DO_PC:8080/`. O site oferece sliders RGB, pré-visualização, cores prontas e botão para apagar o LED.

## Executar com Terminator

O fluxo serial usa três terminais. Se o Terminator ainda não estiver instalado:

```bash
sudo apt install terminator
```

Abra-o com:

```bash
terminator
```

Crie três painéis usando `Ctrl+Shift+O` e `Ctrl+Shift+E`. Execute um comando em cada painel:

### Painel 1 — micro-ROS Agent

```bash
cd /home/victorius/robo_movel
env -u AMENT_PREFIX_PATH -u CMAKE_PREFIX_PATH -u COLCON_PREFIX_PATH \
bash -lc 'source /opt/ros/humble/setup.bash && \
source /home/victorius/robo_movel/.build/uros_ws/install/local_setup.bash && \
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -v4'
```

### Painel 2 — rosbridge

```bash
env -u AMENT_PREFIX_PATH -u CMAKE_PREFIX_PATH -u COLCON_PREFIX_PATH \
bash -lc 'source /opt/ros/humble/setup.bash && \
source /home/victorius/esp32_ros/ros2_ws/install/local_setup.bash && \
ros2 launch rosbridge_server rosbridge_websocket_launch.xml'
```

### Painel 3 — servidor do site

```bash
cd /home/victorius/robo_movel
python3 -m http.server 8080 --directory web
```

Descubra o endereço com `hostname -I` e abra `http://IP_DO_PC:8080/`. Para encerrar, pressione `Ctrl+C` no painel correspondente. Não execute `scripts/iniciar.sh` nesse fluxo, pois ele inicia o Agent UDP e este firmware usa a porta serial.

## Verificar o tópico

```bash
env -u AMENT_PREFIX_PATH -u CMAKE_PREFIX_PATH -u COLCON_PREFIX_PATH \
bash -lc 'source /opt/ros/humble/setup.bash && \
source /home/victorius/esp32_ros/ros2_ws/install/local_setup.bash && \
ros2 topic echo /led_color esp32_msgs/msg/Color'
```

## Estrutura

```text
robo_movel/
├── firmware/esp32_ros_led_topic/esp32_ros_led_topic.ino
├── firmware/teste_microros/
├── firmware/teste_microros_s3/
├── scripts/
├── web/index.html
├── .gitignore
└── README.md
```

## Observações

- O IP pode mudar após reiniciar o notebook.
- A mensagem `Color` usa campos `int8`; o site converte internamente RGB `0–255` para o formato ROS.
- Para controlar motores, a próxima evolução recomendada é um tópico contínuo `/cmd_vel` com `geometry_msgs/msg/Twist` e watchdog de segurança no ESP32.
