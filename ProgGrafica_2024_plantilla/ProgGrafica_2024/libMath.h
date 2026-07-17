#pragma once
#include <iostream>
#include <cmath>

#define PI 3.14159265f
#define TO_RAD (PI / 180.0f)
#define TO_ANGLE (180 / PI)

using namespace std;

typedef struct {
	// Los elementos comparten la dirección en memoria.
	// Sirve para interpretar datos de forma diferente
	union {
		struct {
			float x;
			float y;
			float z;
			float w;
		};
		struct {
			float r;
			float g;
			float b;
			float a;
		};
		float v[4];
	};

}vector4float;

typedef struct {
	union {
		struct {
			float i;
			float j;
			float k;
			float w;
		};
		float v[4];
	};

}quaternion4d;

typedef struct {
	union {
		vector4float rows[4];
		float elements[16];
		float matrix[4][4];
	};

}matrix4x4float;

//------------------------ FUNCIONES VECTORES ---------------------------//

inline vector4float make_vector4f(float x, float y, float z, float w) {
	vector4float new_vector = { x, y, z, w };
	return new_vector;
}
inline vector4float normalize(vector4float v) {
	// Módulo solo de las componentes x, y, z
	float module = sqrt(v.x * v.x + v.y * v.y + v.z * v.z);

	vector4float res{};
	if (v.w == 1) {
		// << "Error: Se ha tratado de normalizar un punto se ha devuelto el punto";
		return v;
	}
	if (module > 0.0f) {
		res.x = v.x / module;
		res.y = v.y / module;
		res.z = v.z / module;
		// solo se puden normalizar vectores
		res.w = 0;
	}
	else {
		//cout << "Error: se ha devuelto el mismo vector porque es nulo" << endl;
		// Si el módulo es 0, devolvemos el vector original para evitar error
		res = v;
	}
	return res;
}

inline vector4float operator +(vector4float v1, vector4float v2) {
	vector4float res{};
	res.x = v1.x + v2.x;
	res.y = v1.y + v2.y;
	res.z = v1.z + v2.z;

	if (v1.w == 0 && v2.w == 0)
		res.w = 0;
	else if ((v1.w == 1 && v2.w == 0) || (v1.w == 0 && v2.w == 1))
		res.w = 1;
	else {
		//cout << "Advertencia: suma de dos puntos, no es geométricamente válida" << endl;
		res.w = 1;
	}

	return res;
}


inline vector4float operator -(vector4float v1, vector4float v2) {
	vector4float res{};
	res.x = v1.x - v2.x;
	res.y = v1.y - v2.y;
	res.z = v1.z - v2.z;

	if (v1.w == 0 && v2.w == 0)
		res.w = 0;
	else if (v1.w == 1 && v2.w == 0)
		res.w = 1;
	else if (v1.w == 1 && v2.w == 1)
		res.w = 0;
	else {
		//cout << "Advertencia: vector - punto, no es geométricamente válido" << endl;
		res.w = 0;
	}

	return res;
}

inline float dot_product(vector4float v1, vector4float v2) {
	return (v1.x * v2.x + v1.y * v2.y + v1.z * v2.z);
}
inline vector4float cross_product(vector4float v1, vector4float v2) {
	vector4float res{};
	res.x = v1.y * v2.z - v1.z * v2.y;
	res.y = v1.z * v2.x - v1.x * v2.z;
	res.z = v1.x * v2.y - v1.y * v2.x;
	res.w = 0.0f; // El resultado del producto cruz es un vector, por lo que w se establece a 0 siempre
	return res;
}
// Función extra para multiplicar por escalar
inline vector4float operator *(vector4float vector, float scalar) {
	vector4float res_vector;
	for (int i = 0; i < 3; i++) {
		res_vector.v[i] = vector.v[i] * scalar;
	}
	res_vector.w = vector.w;
	return res_vector;
}


/*------------------------ FUNCIONES MATRICES ---------------------------*/


inline matrix4x4float make_identityf() {
	matrix4x4float res = { 0 }; // Inicializa todo a 0 
	for (int i = 0; i < 4; i++) res.matrix[i][i] = 1.0f;
	return res;
}

inline matrix4x4float make_traslate(float X, float Y, float Z) {
	matrix4x4float translated_matrix;

	translated_matrix = make_identityf();
	translated_matrix.matrix[0][3] = X;
	translated_matrix.matrix[1][3] = Y;
	translated_matrix.matrix[2][3] = Z;

	return translated_matrix;
}

inline matrix4x4float operator *(matrix4x4float m1, matrix4x4float m2) {
	matrix4x4float res_matrix{};
	float temp = 0.0f;

	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			for (int k = 0; k < 4; k++) {
				temp += m1.rows[i].v[k] * m2.rows[k].v[j];
			}
			res_matrix.rows[i].v[j] = temp;
			temp = 0.0f;
		}
	}

	return res_matrix;
}

inline vector4float operator *(matrix4x4float matrix, vector4float vector) {
	vector4float res_vector{};
	float temp = 0.0f;
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			temp += matrix.rows[i].v[j] * vector.v[j];
		}
		res_vector.v[i] = temp;
		temp = 0.0f;
	}

	return res_vector;
}

inline matrix4x4float operator *(matrix4x4float matrix, float scalar) {
	matrix4x4float res_matrix{};

	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			res_matrix.rows[i].v[j] = matrix.rows[i].v[j] * scalar;
		}
	}

	return res_matrix;
}

inline matrix4x4float operator +(matrix4x4float m1, matrix4x4float m2) {
	matrix4x4float res_matrix{};

	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			res_matrix.rows[i].v[j] = m1.rows[i].v[j] + m2.rows[i].v[j];
		}
	}

	return res_matrix;
}

inline matrix4x4float operator -(matrix4x4float m1, matrix4x4float m2) {
	matrix4x4float res_matrix{};

	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			res_matrix.rows[i].v[j] = m1.rows[i].v[j] - m2.rows[i].v[j];
		}
	}


	return res_matrix;
}

// Rotación en el eje X
inline matrix4x4float make_rotateX(float angleDegrees) {
	float a = angleDegrees * TO_RAD; // Conversión a radianes
	matrix4x4float m = make_identityf();
	m.matrix[1][1] = cos(a);
	m.matrix[1][2] = -sin(a);
	m.matrix[2][1] = sin(a);
	m.matrix[2][2] = cos(a);
	return m;
}

// Rotación en el eje Y
inline matrix4x4float make_rotateY(float angleDegrees) {
	float a = angleDegrees * TO_RAD; // Conversión a radianes
	matrix4x4float m = make_identityf();
	m.matrix[0][0] = cos(a);
	m.matrix[0][2] = sin(a);
	m.matrix[2][0] = -sin(a);
	m.matrix[2][2] = cos(a);
	return m;
}

// Rotación en el eje Z 
inline matrix4x4float make_rotateZ(float angleDegrees) {
	float a = angleDegrees * TO_RAD; // Conversión a radianes
	matrix4x4float m = make_identityf();
	m.matrix[0][0] = cos(a);
	m.matrix[0][1] = -sin(a);
	m.matrix[1][0] = sin(a);
	m.matrix[1][1] = cos(a);
	return m;
}

// Rotación combinada 
inline matrix4x4float make_rotate(float angleX, float angleY, float angleZ) {
	return make_rotateZ(angleZ) * make_rotateY(angleY) * make_rotateX(angleX);
}

inline matrix4x4float make_scale(float X, float Y, float Z) {
	matrix4x4float scaled_matrix = { 0 };

	// Definimos solo los elementos de la diagonal principal
	scaled_matrix.matrix[0][0] = X;
	scaled_matrix.matrix[1][1] = Y;
	scaled_matrix.matrix[2][2] = Z;
	scaled_matrix.matrix[3][3] = 1.0f; // La w debe ser 1 para no colapsar la proyección

	return scaled_matrix;
}

inline matrix4x4float make_transposed(matrix4x4float matrix) {
	matrix4x4float transposed_matrix{};

	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			transposed_matrix.rows[i].v[j] = matrix.rows[j].v[i];
		}
	}


	return transposed_matrix;
}

inline matrix4x4float make_inverse(matrix4x4float matrix) {
	matrix4x4float inversed_matrix = make_identityf();
	bool check = true;

	for (int i = 0; i < 4; i++) {
		// Buscar el pivote más grande (Permutar filas)
		int filaPivote = i;
		float maxValor = fabsf(matrix.matrix[i][i]);

		for (int k = i + 1; k < 4; k++) {
			if (fabsf(matrix.matrix[k][i]) > maxValor) {
				maxValor = fabsf(matrix.matrix[k][i]);
				filaPivote = k;
			}
		}

		// Intercambiamos si hemos encontrado una fila mejor
		if (filaPivote != i) {
			vector4float tempRow = matrix.rows[i];
			matrix.rows[i] = matrix.rows[filaPivote];
			matrix.rows[filaPivote] = tempRow;

			vector4float tempInv = inversed_matrix.rows[i];
			inversed_matrix.rows[i] = inversed_matrix.rows[filaPivote];
			inversed_matrix.rows[filaPivote] = tempInv;
		}

		// Comprobar si el pivote es válido
		float pivot = matrix.matrix[i][i];
		if (pivot > -0.00001f && pivot < 0.00001f) {
			// Si después de permutar sigue siendo 0, la matriz no tiene inversa
			return make_identityf();
		}

		// Normalizar y eliminar (Gauss-Jordan)
		float factorInverso = 1.0f / pivot;
		matrix.rows[i] = matrix.rows[i] * factorInverso;
		inversed_matrix.rows[i] = inversed_matrix.rows[i] * factorInverso;

		for (int j = 0; j < 4; j++) {
			if (i != j) {
				float factor = matrix.matrix[j][i];
				matrix.rows[j] = matrix.rows[j] - (matrix.rows[i] * factor);
				inversed_matrix.rows[j] = inversed_matrix.rows[j] - (inversed_matrix.rows[i] * factor);
			}
		}
	}

	// Asegurar que el resultado es válido
	matrix4x4float identidadReal = make_identityf();
	float epsilon = 0.0001f; // Margen de error permitido 

	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			// Calculamos la diferencia absoluta entre lo que nos ha quedado y la identidad
			if (fabsf(matrix.matrix[i][j] - identidadReal.matrix[i][j]) > epsilon) {
				check = false;
			}
		}
	}

	if (check) {
		return inversed_matrix;
	}
	else {
		// Devolver una identidad y un mensaje de error por consola.
		//std::cout << "Error: Matriz no invertible." << std::endl;
		return make_identityf();
	}
}

/*------------------------ CUATERNIONES ---------------------------*/

// Crea un cuaternión a partir de un eje (x, y, z) y un ángulo en grados
inline quaternion4d make_quaternion(float x, float y, float z, float angleDegrees) {
	// Normalizamos el eje de rotación primero
	float mag = sqrt(x * x + y * y + z * z);
	float nx = x / mag;
	float ny = y / mag;
	float nz = z / mag;

	// Convertimos el ángulo a radianes y calculamos el seno/coseno de la mitad
	float a = angleDegrees * TO_RAD;
	float sen = sin(a / 2.0f);

	quaternion4d q{};
	q.i = nx * sen;
	q.j = ny * sen;
	q.k = nz * sen;
	q.w = cos(a / 2.0f); // Parte real del cuaternión
	return q;
}

// Convierte un cuaternión en una matriz de rotación 4x4 completa
inline matrix4x4float make_rotate(quaternion4d q) {
	matrix4x4float m = make_identityf();
	float x = q.i, y = q.j, z = q.k, w = q.w;

	// Fórmulas de conversión de Cuaternión a Matriz de Rotación
	m.matrix[0][0] = 1.0f - 2.0f * (y * y + z * z);
	m.matrix[0][1] = 2.0f * (x * y - w * z);
	m.matrix[0][2] = 2.0f * (x * z + w * y);

	m.matrix[1][0] = 2.0f * (x * y + w * z);
	m.matrix[1][1] = 1.0f - 2.0f * (x * x + z * z);
	m.matrix[1][2] = 2.0f * (y * z - w * x);

	m.matrix[2][0] = 2.0f * (x * z - w * y);
	m.matrix[2][1] = 2.0f * (y * z + w * x);
	m.matrix[2][2] = 1.0f - 2.0f * (x * x + y * y);

	m.matrix[3][3] = 1.0f; // Aseguramos que w no se altere
	return m;
}

/*------------------------ CALCULOS ---------------------------*/

inline float clamp_float(float value, float min, float max) {
	float result = 0;
	if (value > max) result = max;
	else if (value < min) result = min;
	else result = value;

	return result;
}