#include "EventManager.h"

void EventManager::initEventManager(GLFWwindow* window)
{
    EventManager::window = window;

    // Registra el callback para el teclado
    glfwSetKeyCallback(window, keyboardManager);

    // Registrar el callback para los botones del ratón
    glfwSetMouseButtonCallback(window, mouseButtonManager);

    // Registrar el callback para la posición del ratón
    glfwSetCursorPosCallback(window, mousePosManager);
}

void EventManager::keyboardManager(GLFWwindow* window, int key, int scancode, int action, int mods) {
    // Añadimos GLFW_REPEAT para mayor fluidez (tecla mantenida)
    switch (action) {
    case GLFW_PRESS:
    case GLFW_REPEAT: {
        EventManager::keyMap[key] = true;
    } break;
    case GLFW_RELEASE: {
        EventManager::keyMap[key] = false;
    } break;
    }
}

void EventManager::mousePosManager(GLFWwindow* window, double xpos, double ypos)
{
    EventManager::posMX = xpos;
    EventManager::posMY = ypos;
}

void EventManager::mouseButtonManager(GLFWwindow* window, int button, int action, int mods)
{   
     // Si son botones trabaja igual que los botones del teclado,
     // actualizando el mapa de estado.
    switch (action) {
    case GLFW_PRESS:
    case GLFW_REPEAT: {
        EventManager::mouseState[button] = true;
    } break;
    case GLFW_RELEASE: {
		// Escribe en mouseState que el botón ha sido soltado 
        EventManager::mouseState[button] = false;
    } break;
    }
}

void EventManager::updateEvents()
{
    // Polling de eventos de GLFW
    glfwPollEvents();
}