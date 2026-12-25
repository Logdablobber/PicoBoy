#pragma once
#include "glm/glm/vec2.hpp"
#include "glm/glm/mat3x3.hpp"
#include <algorithm>
#include <vector>
#include <numeric>
#include <optional>
using namespace std;

namespace helper
{
	bool clockwise_less(glm::vec2 p1, glm::vec2 p2, glm::vec2 center);

	/// @brief
	/// Sorts a set of 4 points in clockwise order
	/// @param points
	void sort_clockwise(glm::vec2 points[4]);

	float area_in_rect(glm::vec2 top_left, glm::vec2 size, glm::vec2 *verts, uint16_t vert_count);

	class Transform
	{
	private:
		glm::mat3 matrix;
		std::optional<glm::mat3> inverse;

	public:
		Transform(glm::mat3 matrix)
		{
			this->matrix = matrix;
		}

		inline void mult(glm::mat3 other)
		{
			this->matrix = other * this->matrix;
			if (this->inverse.has_value())
			{
				this->inverse = glm::inverse(this->matrix);
			}
		}

		inline glm::mat3 get()
		{
			return this->matrix;
		}

		inline glm::mat3 get_inverse()
		{
			if (!this->inverse.has_value())
			{
				this->inverse = glm::inverse(this->matrix);
			}

			return *this->inverse;
		}
	};
}