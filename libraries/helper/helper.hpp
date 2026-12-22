#pragma once
#include "glm/glm/vec2.hpp"
#include <algorithm>
#include <vector>
#include <numeric>
using namespace std;

namespace helper
{
	bool clockwise_less(glm::vec2 p1, glm::vec2 p2, glm::vec2 center);

	/// @brief 
	/// Sorts a set of 4 points in clockwise order
	/// @param points 
	void sort_clockwise(glm::vec2 points[4]);

	float area_in_rect(glm::vec2 top_left, glm::vec2 size, glm::vec2 *verts, uint16_t vert_count);
}