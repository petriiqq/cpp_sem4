#ifndef POINTCLOUD_H_
#define POINTCLOUD_H_

#include <string>
#include <stdexcept>
#include <vector>
#include <memory>
#include <cmath>

// The lidar's pointcloud contains coordinates of point (X, Y and Z) and Intencity of ret beam for point (I) and beam ring (R)
// Also it can contains Distance (D), Azimuth (A) and Timestamp (T)

class PointCloud {
public:
	virtual ~PointCloud() = default;

	void Init(size_t points_count) {
		size_ = points_count;
		points_.resize(size_ * GetPointSize());
	}

	void AddPoint(const std::vector<double>& point, size_t ind) {
		if (point.size() != GetPointSize())
			throw std::runtime_error("Point has unsuported size = " + std::to_string(point.size()) + " for type " + GetType());

		for (size_t i = 0; i < point.size(); ++i)
			points_[GetPointSize() * ind + i] = point[i];
	}

	void SetRawData(std::vector<double> points, size_t count) {
		points_ = std::move(points);
		size_ = count;
	}

	size_t GetSize() const { return size_; }
	const std::vector<double>& GetPoints() const { return points_; }

	virtual std::string GetType() const = 0;
	virtual size_t GetPointSize() const = 0;
	virtual double GetDistance(size_t index) const = 0;
	virtual double GetAzimuth(size_t index) const = 0;
	virtual std::unique_ptr<PointCloud> Create() const = 0;

protected:
	std::vector<double> points_;
	size_t size_ = 0;
};

class XYZIRPointCloud : public PointCloud {
public:
	std::string GetType() const override { return "XYZIR"; }
	size_t GetPointSize() const override { return 5; }
	double GetDistance(size_t index) const override {
		return std::hypot(points_[index * 5 + 0], points_[index * 5 + 1], points_[index * 5 + 2]);
	}
	double GetAzimuth(size_t index) const override {
		return std::atan2(points_[index * 5 + 1], points_[index * 5 + 0]);
	}
	std::unique_ptr<PointCloud> Create() const override {
		return std::make_unique<XYZIRPointCloud>();
	}
};

class XYZIRDATPointCloud : public PointCloud {
public:
	std::string GetType() const override { return "XYZIRDAT"; }
	size_t GetPointSize() const override { return 8; }
	double GetDistance(size_t index) const override {
		return points_[index * 8 + 5];
	}
	double GetAzimuth(size_t index) const override {
		return points_[index * 8 + 6];
	}
	std::unique_ptr<PointCloud> Create() const override {
		return std::make_unique<XYZIRDATPointCloud>();
	}
};

// For tests
inline void FillPointCloud(PointCloud* pc, size_t points_count, const std::vector<double>& data) {
	pc->Init(points_count);
	for (size_t i = 0; i < points_count; ++i) {
		pc->AddPoint(std::vector<double>{data.begin() + pc->GetPointSize() * i,
		                                data.begin() + pc->GetPointSize() * (i + 1)}, i);
	}
}

#endif //POINTCLOUD_H_
