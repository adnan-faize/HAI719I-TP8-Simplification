#pragma once

#include "glm/glm.hpp"
#include "polyscope/curve_network.h"
#include "polyscope/surface_mesh.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <unordered_map>
#include <unordered_set>
#include <vector>

inline void printMeshInfo(polyscope::SurfaceMesh &mesh) {
  std::cout << "Number of vertices: " << mesh.nVertices() << std::endl;
  std::cout << "Number of faces: " << mesh.nFaces() << std::endl;
  std::cout << "Bounding box min (mesh): (" << std::get<0>(mesh.boundingBox()).x
            << ", " << std::get<0>(mesh.boundingBox()).y << ", "
            << std::get<0>(mesh.boundingBox()).z << ")" << std::endl;
  std::cout << "Bounding box max (mesh): (" << std::get<1>(mesh.boundingBox()).x
            << ", " << std::get<1>(mesh.boundingBox()).y << ", "
            << std::get<1>(mesh.boundingBox()).z << ")" << std::endl;
}

inline void computeBoundingBox(const std::vector<glm::vec3> &points,
                               glm::vec3 &bmin, glm::vec3 &bmax) {
  if (points.empty()) {
    bmin = glm::vec3(0.0f);
    bmax = glm::vec3(0.0f);
    return;
  }

  bmin = points[0];
  bmax = points[0];
  for (const auto &p : points) {
    bmin = glm::min(bmin, p);
    bmax = glm::max(bmax, p);
  }

  std::cout << "Bounding box min (computed): (" << bmin.x << ", " << bmin.y
            << ", " << bmin.z << ")" << std::endl;
  std::cout << "Bounding box max (computed): (" << bmax.x << ", " << bmax.y
            << ", " << bmax.z << ")" << std::endl;
}

inline polyscope::CurveNetwork *
registerBoundingBoxWireframe(const std::string &name, const glm::vec3 &bmin,
                             const glm::vec3 &bmax) {
  const std::array<glm::vec3, 8> corners = {{
      {bmin.x, bmin.y, bmin.z},
      {bmax.x, bmin.y, bmin.z},
      {bmax.x, bmax.y, bmin.z},
      {bmin.x, bmax.y, bmin.z},
      {bmin.x, bmin.y, bmax.z},
      {bmax.x, bmin.y, bmax.z},
      {bmax.x, bmax.y, bmax.z},
      {bmin.x, bmax.y, bmax.z},
  }};

  const std::array<std::array<std::size_t, 2>, 12> edges = {{
      {0, 1},
      {1, 2},
      {2, 3},
      {3, 0},
      {4, 5},
      {5, 6},
      {6, 7},
      {7, 4},
      {0, 4},
      {1, 5},
      {2, 6},
      {3, 7},
  }};

  auto *box = polyscope::registerCurveNetwork(name, corners, edges);
  box->resetTransform();
  return box;
}

inline glm::ivec3 getGridCoordinates(const glm::vec3 &p, const glm::vec3 &bmin,
                                     float cellSize) {
  return glm::floor((p - bmin) / cellSize);
}

struct IVec3Hash {
  std::size_t operator()(const glm::ivec3 &c) const noexcept {
    std::size_t h1 = static_cast<std::size_t>(c.x) * 73856093u;
    std::size_t h2 = static_cast<std::size_t>(c.y) * 19349663u;
    std::size_t h3 = static_cast<std::size_t>(c.z) * 83492791u;
    return h1 ^ h2 ^ h3;
  }
};

struct SimplificationResult {
  std::vector<glm::vec3> simplifiedPoints;
  std::vector<std::vector<int>> simplifiedFaces;
  std::vector<int> vertexCluster;
  std::vector<float> vertexError;

  int resolution = 0;
  float cellSize = 0.0f;
  std::size_t numDegenerate = 0;
  std::size_t numDuplicates = 0;
  float meanError = 0.0f;
  float maxError = 0.0f;
  double elapsedMs = 0.0;
};

inline SimplificationResult
simplifyMeshVertexClustering(const std::vector<glm::vec3> &vertices,
                             const std::vector<std::vector<int>> &faces,
                             const glm::vec3 &bmin, const glm::vec3 &bmax,
                             int resolution) {
  auto tStart = std::chrono::steady_clock::now();

  SimplificationResult result;
  resolution = std::max(1, resolution);
  result.resolution = resolution;

  if (vertices.empty()) {
    return result;
  }

  // Taille d'une cellule cubique
  float extent =
      glm::max(bmax.x - bmin.x, glm::max(bmax.y - bmin.y, bmax.z - bmin.z));
  float cellSize = std::max(extent / static_cast<float>(resolution), 1e-6f);
  result.cellSize = cellSize;

  // Exercice 3 : assignation des sommets aux groupes (cellules)
  result.vertexCluster.assign(vertices.size(), -1);
  std::unordered_map<glm::ivec3, int, IVec3Hash> cellToCluster;
  cellToCluster.reserve(vertices.size());

  int nextClusterId = 0;
  for (std::size_t i = 0; i < vertices.size(); ++i) {
    glm::ivec3 gridCoord = getGridCoordinates(vertices[i], bmin, cellSize);
    auto [it, inserted] = cellToCluster.emplace(gridCoord, nextClusterId);
    if (inserted) {
      result.vertexCluster[i] = nextClusterId++;
    } else {
      result.vertexCluster[i] = it->second;
    }
  }

  // Exercice 4 : calcul des centroïdes par groupe
  result.simplifiedPoints.assign(nextClusterId, glm::vec3(0.0f));
  std::vector<int> count(nextClusterId, 0);

  for (std::size_t i = 0; i < vertices.size(); ++i) {
    int cid = result.vertexCluster[i];
    if (cid >= 0 && cid < nextClusterId) {
      result.simplifiedPoints[cid] += vertices[i];
      count[cid]++;
    }
  }
  for (int c = 0; c < nextClusterId; ++c) {
    if (count[c] > 0) {
      result.simplifiedPoints[c] /= static_cast<float>(count[c]);
    }
  }

  // Exercice 5 : reconstruction des faces sans dégénérées ni doublons
  result.simplifiedFaces.reserve(faces.size());
  std::unordered_set<glm::ivec3, IVec3Hash> seenFaces;
  seenFaces.reserve(faces.size());

  for (const auto &face : faces) {
    if (face.size() != 3) {
      continue;
    }
    if (face[0] < 0 || static_cast<std::size_t>(face[0]) >= vertices.size() ||
        face[1] < 0 || static_cast<std::size_t>(face[1]) >= vertices.size() ||
        face[2] < 0 || static_cast<std::size_t>(face[2]) >= vertices.size()) {
      continue;
    }

    int c0 = result.vertexCluster[face[0]];
    int c1 = result.vertexCluster[face[1]];
    int c2 = result.vertexCluster[face[2]];
    if (c0 < 0 || c1 < 0 || c2 < 0) {
      continue;
    }

    if (c0 == c1 || c1 == c2 || c2 == c0) {
      result.numDegenerate++;
      continue;
    }

    std::array<int, 3> sortedIndices = {c0, c1, c2};
    std::sort(sortedIndices.begin(), sortedIndices.end());
    glm::ivec3 faceKey(sortedIndices[0], sortedIndices[1], sortedIndices[2]);

    if (seenFaces.insert(faceKey).second) {
      result.simplifiedFaces.push_back({c0, c1, c2});
    } else {
      result.numDuplicates++;
    }
  }

  // Mesure d'écart géométrique : distance entre chaque sommet original
  // et le centroïde de son groupe
  result.vertexError.assign(vertices.size(), 0.0f);
  double sumError = 0.0;
  float maxErr = 0.0f;

  for (std::size_t i = 0; i < vertices.size(); ++i) {
    int cid = result.vertexCluster[i];
    if (cid >= 0 && cid < nextClusterId) {
      float err = glm::distance(vertices[i], result.simplifiedPoints[cid]);
      result.vertexError[i] = err;
      sumError += static_cast<double>(err);
      if (err > maxErr) {
        maxErr = err;
      }
    }
  }

  result.meanError =
      static_cast<float>(sumError / static_cast<double>(vertices.size()));
  result.maxError = maxErr;

  auto tEnd = std::chrono::steady_clock::now();
  result.elapsedMs =
      std::chrono::duration<double, std::milli>(tEnd - tStart).count();
  return result;
}
