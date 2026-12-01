#include "Input.h"

/**
 * @file Input.cpp
 * @brief Implementación de los callbacks de mouse y teclado de GLFW.
 */

bool Input::attach(GLFWwindow* window, int windowHeight) {
    if (window == nullptr) {
        return false;
    }

    m_windowHeight = windowHeight;

    // El user pointer permite que los callbacks estáticos lleguen a esta instancia.
    glfwSetWindowUserPointer(window, this);
    glfwSetCursorPosCallback(window, &Input::cursorPositionCallback); // Recibe el evento de movimiento del mouse
    glfwSetMouseButtonCallback(window, &Input::mouseButtonCallback); // Recibe el evento de presionar botones del mouse
    glfwSetKeyCallback(window, &Input::keyCallback); // Recibe el evento de presionar teclas
    glfwSetCharCallback(window, &Input::charCallback); // Para recibir texto de entrada, no solo el registro de tecla.

    // La estela de la espada sustituye al cursor del sistema.
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);

    // Posición inicial, antes del primer movimiento del mouse.
    double x = 0.0;
    double y = 0.0;
    glfwGetCursorPos(window, &x, &y);
    setMousePosition(x, y);
    return true;
}

void Input::cursorPositionCallback(GLFWwindow* window, double xPos, double yPos) {
    auto* input = static_cast<Input*>(glfwGetWindowUserPointer(window));
    if (input != nullptr) {
        input->setMousePosition(xPos, yPos); // Actualiza la posición del mouse en la instancia de Input
    }
}

void Input::mouseButtonCallback(GLFWwindow* window, int button, int action, int /*mods*/) {
    if (button != GLFW_MOUSE_BUTTON_LEFT) {
        return;
    }

    auto* input = static_cast<Input*>(glfwGetWindowUserPointer(window));
    if (input != nullptr) {
        input->m_mouseDown = (action == GLFW_PRESS); // Actualiza el estado del botón izquierdo del mouse en la instancia de Input
    }
}

void Input::keyCallback(GLFWwindow* window, int key, int /*scancode*/, int action,
                        int /*mods*/) {
    if (action != GLFW_PRESS || key < 0 || key > GLFW_KEY_LAST) {
        return;
    }

    auto* input = static_cast<Input*>(glfwGetWindowUserPointer(window));
    if (input != nullptr) {
        input->m_keysPressed[static_cast<std::size_t>(key)] = true; // Marca la tecla como presionada en la instancia de Input
    }
}

void Input::charCallback(GLFWwindow* window, unsigned int codepoint) {
    if (codepoint < 32 || codepoint > 126) {
        return;  // el atlas de texto solo cubre ASCII imprimible
    }

    auto* input = static_cast<Input*>(glfwGetWindowUserPointer(window));
    if (input != nullptr) {
        input->m_textInput.push_back(static_cast<char>(codepoint)); // Agrega el carácter ingresado a la lista de entrada de texto en la instancia de Input
    }
}

void Input::setMousePosition(double x, double y) {
    // GLFW usa origen arriba-izquierda; el juego usa origen abajo-izquierda.
    // Se invierte la coordenada y para que coincida con el sistema de coordenadas del juego.
    m_mousePosition = Vector2D<float>{
        static_cast<float>(x),
        static_cast<float>(m_windowHeight) - static_cast<float>(y),
    };
}
