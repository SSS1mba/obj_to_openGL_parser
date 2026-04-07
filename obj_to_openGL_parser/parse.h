#pragma once

#include "glut.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <chrono>
#include <unordered_map>
#include <algorithm>
#include <execution> 
#include <memory_resource>  
#include <array>




struct Vertex {
	Vertex(float x, float y, float z)
		: x(x), y(y), z(z)
	{ }

	float x, y, z;
};

class Parser
{
public:
	Parser() = default;
	Parser(const Parser& other) = delete;
	Parser(Parser&& other) = delete;
	Parser& operator=(const Parser& other) = delete;
	Parser& operator=( Parser&& other) = delete;

    // throws std::runtime_error
	void parse_file(const std::string& file_name,size_t number_of_verticles); 

	inline const std::vector<Vertex>& get_vertices() const noexcept;
	inline const std::vector<unsigned int>& get_indices() const noexcept;
	inline const std::vector<float>& get_normals() const noexcept;

	void clear_all();
private:
	std::vector<Vertex> vertices;
	std::vector<unsigned int> indices;
	std::vector<float> normals;


private:
    template<typename T>
    T parse_number(const char*& ptr);

    void normalize_normals_simd(std::vector<float>& normals);
    void normalize_normals_avx(std::vector<float>& normals);
};

//number_of_verticles - the number of vertex triples(i.e., sets of 3 vertices)
void draw_OBJmodel(const std::string& file,void(*procedure)() = nullptr,
					size_t number_of_verticles = 60000);


template<typename T>
T Parser::parse_number(const char*& ptr) {
    T value = 0;
    bool negative = false;


    while (*ptr == ' ' || *ptr == '\t') ptr++;

    if (*ptr == '-') {
        negative = true;
        ptr++;
    }

    
    while (*ptr >= '0' && *ptr <= '9') {
        value = value * 10 + (*ptr - '0');
        ptr++;
    }

    if constexpr (std::is_floating_point_v<T>) {
        if (*ptr == '.') {
            ptr++;
            T fraction = 0;
            T divisor = 1;
            while (*ptr >= '0' && *ptr <= '9') {
                fraction = fraction * 10 + (*ptr - '0');
                divisor *= 10;
                ptr++;
            }
            value += fraction / divisor;
        }
    }

    return negative ? -value : value;
}