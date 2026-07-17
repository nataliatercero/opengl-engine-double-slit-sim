#pragma once
#include "common.h"
#include <map>

class EventManager
{
public:

    // Mapa estático que guarda el estado del teclado (true = pulsado, false = soltado)
    static inline std::map<int, bool> keyMap;

    // Mapa que guarda el estado de los botones del ratón
    static inline std::map<int, bool> mouseState;

    // Posición del ratón en la ventana (inicializadas a 0)
    static inline double posMX = 0.0;
    static inline double posMY = 0.0;

    // Ventana actual para los callbacks
    static inline GLFWwindow* window = nullptr;

    // Inicializa los eventos en la ventana de GLFW 
    static void initEventManager(GLFWwindow* window);

    // Callback de teclado
    static void keyboardManager(GLFWwindow* window, int key, int scancode, int action, int mods);

    // Gestiona la posición del ratón
    static void mousePosManager(GLFWwindow* window, double xpos, double ypos);

    static void mouseButtonManager(GLFWwindow* window, int button, int action, int mods);

    // Actualización de eventos de ventana (Polling)
    static void updateEvents();
};