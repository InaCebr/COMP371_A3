#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

void processInput(GLFWwindow* window) {
	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		glfwSetWindowShouldClose(window, true);
}

// Transformation state, updated by keyPressCallback and rebuilt into a matrix every frame
const float d = 0.1f;
const float s = 1.1f;
glm::vec3 g_translation = glm::vec3(0.0f);
float g_rotationAngleZ = 0.0f;
glm::vec3 g_scale = glm::vec3(1.0f);

// Handles key presses (one action per press)
void keyPressCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
	if (action != GLFW_PRESS)
		return;

	switch (key) {
	case GLFW_KEY_W: g_translation.y += d; break;
	case GLFW_KEY_S: g_translation.y -= d; break;
	case GLFW_KEY_A: g_translation.x -= d; break;
	case GLFW_KEY_D: g_translation.x += d; break;
	case GLFW_KEY_Q: g_rotationAngleZ += 30.0f; break;
	case GLFW_KEY_E: g_rotationAngleZ -= 30.0f; break;
	case GLFW_KEY_R: g_scale.z *= s; break;
	case GLFW_KEY_F: g_scale.z /= s; break;
	}
}

// Vertex Shader
const char* vertexShaderSource = R"glsl(
#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 transform;

void main()
{
    gl_Position = transform * vec4(aPos, 1.0);
}
)glsl";

// Fragment Shader
const char* fragmentShaderSource = R"glsl(
#version 330 core
out vec4 FragColor;

uniform vec3 shapeColor;

void main()
{
    FragColor = vec4(shapeColor, 1.0);
}
)glsl";

int main() {

	// Initialize GLFW
	if (!glfwInit()) {
		std::cout << "Failed to initialize GLFW" << std::endl;
		return -1;
	}

	// Setting up OPENGL version 4.6
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	// Create Window
	GLFWwindow* window = glfwCreateWindow(800, 600, "", NULL, NULL);

	if (!window) {
		std::cout << "Failed to create GLFW window" << std::endl;
		glfwTerminate();
		return -1;
	}

	// Select Context
	glfwMakeContextCurrent(window);
	glfwSetKeyCallback(window, keyPressCallback);

	// Initialize GLEW to load OpenGL function pointers
	glewExperimental = GL_TRUE;
	if (glewInit() != GLEW_OK) {
		std::cout << "Failed to initialize GLEW" << std::endl;
		return -1;
	}

	glViewport(0, 0, 800, 600);
	glEnable(GL_DEPTH_TEST);

	// Compile Vertex Shader
	unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
	glCompileShader(vertexShader);

	// Compile Fragment Shader
	unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
	glCompileShader(fragmentShader);

	// Link Shaders into a Shader Program
	unsigned int shaderProgram = glCreateProgram();
	glAttachShader(shaderProgram, vertexShader);
	glAttachShader(shaderProgram, fragmentShader);
	glLinkProgram(shaderProgram);

	// Shaders are linked into the program now, no longer needed individually
	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);

	// Pyramid vertex data: 5 unique vertices (square base corners 0-3 + apex 4)
	float verticesPyramid[] = {
		-0.5f, -0.5f, -0.5f, // 0: back-left
		 0.5f, -0.5f, -0.5f, // 1: back-right
		 0.5f, -0.5f,  0.5f, // 2: front-right
		-0.5f, -0.5f,  0.5f, // 3: front-left
		 0.0f,  0.5f,  0.0f  // 4: apex
	};

	// Indices describing the 6 triangles (2 base + 4 sides) built from the 5 unique vertices
	unsigned int indicesPyramid[] = {
		0, 1, 2,  0, 2, 3, // base
		3, 2, 4,           // front
		2, 1, 4,           // right
		1, 0, 4,           // back
		0, 3, 4            // left
	};

	// Set up VAO, VBO, and EBO
	unsigned int VAO, VBO, EBO;
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);

	glBindVertexArray(VAO);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(verticesPyramid), verticesPyramid, GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indicesPyramid), indicesPyramid, GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	glBindVertexArray(0);

	// Fixed camera, angled so depth (z) is visible, using an orthographic projection
	glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 1.5f, 3.0f), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	float aspect = 800.0f / 600.0f;
	glm::mat4 projection = glm::ortho(-aspect, aspect, -1.0f, 1.0f, 0.1f, 100.0f);

	// Render Loop
	while (!glfwWindowShouldClose(window)) {
		processInput(window);

		glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glUseProgram(shaderProgram);

		// Build the model matrix from the current translation/rotation/scale state
		glm::mat4 model = glm::mat4(1.0f);
		model = glm::translate(model, g_translation);
		model = glm::rotate(model, glm::radians(g_rotationAngleZ), glm::vec3(0.0f, 0.0f, 1.0f));
		model = glm::scale(model, g_scale);

		glm::mat4 transform = projection * view * model;
		glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "transform"), 1, GL_FALSE, glm::value_ptr(transform));
		glUniform3f(glGetUniformLocation(shaderProgram, "shapeColor"), 1.0f, 0.5f, 0.2f);

		glBindVertexArray(VAO);
		glDrawElements(GL_TRIANGLES, 18, GL_UNSIGNED_INT, 0);

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glDeleteVertexArrays(1, &VAO);
	glDeleteBuffers(1, &VBO);
	glDeleteBuffers(1, &EBO);
	glDeleteProgram(shaderProgram);
	glfwTerminate();
	return 0;
}