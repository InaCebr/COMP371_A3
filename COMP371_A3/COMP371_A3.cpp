#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
//for object loading
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <cfloat>
#include <algorithm>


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
	case GLFW_KEY_R: g_scale *= s; break;
	case GLFW_KEY_F: g_scale /= s; break;
		// or can scale just on the z axis with g_scale.z *= s; and g_scale.z /= s;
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

// Checks a shader's compile status (or a program's link status) and logs the error, if any
void checkShaderErrors(unsigned int id, const std::string& type) {
	int success;
	char infoLog[1024];
	if (type == "PROGRAM") {
		glGetProgramiv(id, GL_LINK_STATUS, &success);
		if (!success) {
			glGetProgramInfoLog(id, 1024, NULL, infoLog);
			std::cout << "Shader program linking failed:\n" << infoLog << std::endl;
		}
	}
	else {
		glGetShaderiv(id, GL_COMPILE_STATUS, &success);
		if (!success) {
			glGetShaderInfoLog(id, 1024, NULL, infoLog);
			std::cout << type << " shader compilation failed:\n" << infoLog << std::endl;
		}
	}
}

// Loading the object
bool loadOBJ(const char* path, std::vector<float>& outVertices, std::vector<unsigned int>& outIndices) {
	std::ifstream file(path);
	if (!file.is_open()) {
		std::cout << "Failed to open OBJ file: " << path << std::endl;
		return false;
	}

	std::vector<glm::vec3> positions;
	std::string line;

	while (std::getline(file, line)) {
		std::istringstream ss(line);
		std::string prefix;
		ss >> prefix;

		if (prefix == "v") {
			glm::vec3 pos;
			ss >> pos.x >> pos.y >> pos.z;
			positions.push_back(pos);
		}
		else if (prefix == "f") {
			unsigned int idx[3];
			for (int i = 0; i < 3; i++) {
				std::string token;
				ss >> token;
				std::string vStr = token.substr(0, token.find('/'));
				idx[i] = static_cast<unsigned int>(std::stoi(vStr) - 1);
			}
			outIndices.push_back(idx[0]);
			outIndices.push_back(idx[1]);
			outIndices.push_back(idx[2]);
		}
	}
	file.close();

	glm::vec3 minB(FLT_MAX), maxB(-FLT_MAX);
	for (auto& p : positions) {
		minB.x = std::min(minB.x, p.x); maxB.x = std::max(maxB.x, p.x);
		minB.y = std::min(minB.y, p.y); maxB.y = std::max(maxB.y, p.y);
		minB.z = std::min(minB.z, p.z); maxB.z = std::max(maxB.z, p.z);
	}
	glm::vec3 center = (minB + maxB) * 0.5f;
	glm::vec3 extent = maxB - minB;
	float maxExtent = std::max(extent.x, std::max(extent.y, extent.z));
	float scaleFactor = (maxExtent > 0.0f) ? (1.5f / maxExtent) : 1.0f;

	for (auto& p : positions) {
		glm::vec3 adjusted = (p - center) * scaleFactor;
		outVertices.push_back(adjusted.x);
		outVertices.push_back(adjusted.y);
		outVertices.push_back(adjusted.z);
	}

	std::cout << "Loaded OBJ: " << positions.size() << " vertices, " << (outIndices.size() / 3) << " triangles." << std::endl;
	return true;
}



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
	checkShaderErrors(vertexShader, "VERTEX");

	// Compile Fragment Shader
	unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
	glCompileShader(fragmentShader);
	checkShaderErrors(fragmentShader, "FRAGMENT");

	// Link Shaders into a Shader Program
	unsigned int shaderProgram = glCreateProgram();
	glAttachShader(shaderProgram, vertexShader);
	glAttachShader(shaderProgram, fragmentShader);
	glLinkProgram(shaderProgram);
	checkShaderErrors(shaderProgram, "PROGRAM");

	// Shaders are linked into the program now, no longer needed individually
	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);


	// Load the chair mesh exported from blender
	std::vector<float> chairVertices;
	std::vector<unsigned int> chairIndices;
	if (!loadOBJ("chair.obj", chairVertices, chairIndices)) {
		std::cout << "Could not load chair.obj" << std::endl;
		glfwTerminate();
		return -1;
	}

	// Set up VAO, VBO, and EBO
	unsigned int VAO, VBO, EBO;
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);

	glBindVertexArray(VAO);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, chairVertices.size() * sizeof(float), chairVertices.data(), GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, chairIndices.size() * sizeof(unsigned int), chairIndices.data(), GL_STATIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	glBindVertexArray(0);

	// For Wireframe mode
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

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
		glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(chairIndices.size()), GL_UNSIGNED_INT, 0);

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