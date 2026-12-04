
#include <Arduino.h>

// ==========================================
// PROYECTO: SEMAFORO INTELIGENTE - GRUPO 11
// ==========================================

// Pines de los LEDs
const int LED_ROJO = 25;
const int LED_AMARILLO = 26;
const int LED_VERDE = 27;

// Pines de los pulsadores
const int BTN_CRUCE = 32;
const int BTN_REINICIO = 33;

// Tiempos expresados en milisegundos
const unsigned long TIEMPO_VERDE = 5000;
const unsigned long TIEMPO_AMARILLO = 3000;
const unsigned long TIEMPO_SEGURIDAD_PREVIA = 2000;
const unsigned long TIEMPO_CRUCE = 10000;
const unsigned long TIEMPO_SEGURIDAD_FINAL = 2000;
const unsigned long ANTIRREBOTE = 50;

// Estados del sistema
enum Estado {
    VERDE,
    AMARILLO,
    SEGURIDAD_PREVIA,
    CRUCE_PEATONAL,
    SEGURIDAD_FINAL
};

Estado estadoActual = VERDE;

bool solicitudPendiente = false;
unsigned long inicioEstado = 0;

// Estructura para controlar el rebote de los botones
struct Pulsador {
    int pin;
    bool lecturaAnterior;
    bool estadoEstable;
    unsigned long ultimoCambio;
};

Pulsador botonCruce = {
    BTN_CRUCE, HIGH, HIGH, 0
};

Pulsador botonReinicio = {
    BTN_REINICIO, HIGH, HIGH, 0
};

// Detectar una pulsacion sin utilizar delay()
bool detectarPulsacion(Pulsador &boton) {
    bool lectura = digitalRead(boton.pin);
    unsigned long ahora = millis();

    if (lectura != boton.lecturaAnterior) {
        boton.ultimoCambio = ahora;
        boton.lecturaAnterior = lectura;
    }

    if (ahora - boton.ultimoCambio >= ANTIRREBOTE) {
        if (lectura != boton.estadoEstable) {
            boton.estadoEstable = lectura;

            if (boton.estadoEstable == LOW) {
                return true;
            }
        }
    }

    return false;
}

// Controlar las luces del semaforo
void actualizarLuces() {
    digitalWrite(LED_ROJO, LOW);
    digitalWrite(LED_AMARILLO, LOW);
    digitalWrite(LED_VERDE, LOW);

    switch (estadoActual) {
        case VERDE:
            digitalWrite(LED_VERDE, HIGH);
            break;

        case AMARILLO:
            digitalWrite(LED_AMARILLO, HIGH);
            break;

        default:
            digitalWrite(LED_ROJO, HIGH);
            break;
    }
}

// Cambiar de estado y registrar el evento
void cambiarEstado(Estado nuevoEstado) {
    estadoActual = nuevoEstado;
    inicioEstado = millis();

    actualizarLuces();

    Serial.print("[");
    Serial.print(inicioEstado);
    Serial.print(" ms] ESTADO: ");

    switch (estadoActual) {
        case VERDE:
            Serial.println(
                "VERDE - Transito vehicular permitido"
            );
            break;

        case AMARILLO:
            Serial.println(
                "AMARILLO - Advertencia vehicular"
            );
            break;

        case SEGURIDAD_PREVIA:
            Serial.println(
                "ROJO - Seguridad previa"
            );
            break;

        case CRUCE_PEATONAL:
            Serial.println(
                "ROJO - Cruce peatonal permitido"
            );
            break;

        case SEGURIDAD_FINAL:
            Serial.println(
                "ROJO - Seguridad final"
            );
            break;
    }
}

// Configuracion inicial
void setup() {
    Serial.begin(115200);

    pinMode(LED_ROJO, OUTPUT);
    pinMode(LED_AMARILLO, OUTPUT);
    pinMode(LED_VERDE, OUTPUT);

    pinMode(BTN_CRUCE, INPUT_PULLUP);
    pinMode(BTN_REINICIO, INPUT_PULLUP);

    Serial.println("================================");
    Serial.println("SEMAFORO INTELIGENTE - ESP32");
    Serial.println("Proyecto IoT - Grupo 11");
    Serial.println("Sistema inicializado correctamente");
    Serial.println("================================");

    cambiarEstado(VERDE);
}

// Bucle principal
void loop() {

    // BOTON 1: Solicitar cruce peatonal
    if (detectarPulsacion(botonCruce)) {

        if (estadoActual == VERDE) {

            if (!solicitudPendiente) {
                solicitudPendiente = true;

                Serial.println(
                    "[SOLICITUD] Cruce peatonal registrado"
                );
            } else {
                Serial.println(
                    "[INFO] Ya existe una solicitud"
                );
            }

        } else {
            Serial.println(
                "[INFO] Ciclo peatonal en ejecucion"
            );
        }
    }

    // BOTON 2: Reiniciar solicitud
    if (detectarPulsacion(botonReinicio)) {

        if (estadoActual == VERDE) {

            if (solicitudPendiente) {
                solicitudPendiente = false;

                Serial.println(
                    "[REINICIO] Solicitud cancelada"
                );
            } else {
                Serial.println(
                    "[REINICIO] No existe solicitud pendiente"
                );
            }

        } else {
            solicitudPendiente = false;

            Serial.println(
                "[SEGURIDAD] Reinicio recibido"
            );

            Serial.println(
                "[SEGURIDAD] Fase protegida, no se interrumpe"
            );
        }
    }

    // Temporizacion no bloqueante
    unsigned long tiempoTranscurrido =
        millis() - inicioEstado;

    // Maquina de estados
    switch (estadoActual) {

        case VERDE:

            if (solicitudPendiente &&
                tiempoTranscurrido >= TIEMPO_VERDE) {

                solicitudPendiente = false;
                cambiarEstado(AMARILLO);
            }
            break;

        case AMARILLO:

            if (tiempoTranscurrido >= TIEMPO_AMARILLO) {
                cambiarEstado(SEGURIDAD_PREVIA);
            }
            break;

        case SEGURIDAD_PREVIA:

            if (tiempoTranscurrido >=
                TIEMPO_SEGURIDAD_PREVIA) {

                cambiarEstado(CRUCE_PEATONAL);
            }
            break;

        case CRUCE_PEATONAL:

            if (tiempoTranscurrido >= TIEMPO_CRUCE) {
                cambiarEstado(SEGURIDAD_FINAL);
            }
            break;

        case SEGURIDAD_FINAL:

            if (tiempoTranscurrido >=
                TIEMPO_SEGURIDAD_FINAL) {

                cambiarEstado(VERDE);
            }
            break;
    }
}
