#include "./tp.h"
#include "obj_reader.h"
#include "polyscope/point_cloud.h"
#include "polyscope/polyscope.h"
#include "polyscope/surface_mesh.h"

struct AppState {
  std::vector<glm::vec3> vertices;
  std::vector<std::vector<int>> faces;
  glm::vec3 bmin{0.0f};
  glm::vec3 bmax{0.0f};

  polyscope::SurfaceMesh *inputMesh = nullptr;
  polyscope::SurfaceMesh *simplifiedMesh = nullptr;
  polyscope::PointCloud *centroidCloud = nullptr;
  polyscope::CurveNetwork *bboxWireframe = nullptr;
  polyscope::Quantity *clusterQty = nullptr;
  polyscope::Quantity *errorQty = nullptr;

  int resolution = 25;
  int appliedResolution = 25;
  bool autoUpdate = false;
  bool sideBySide = true;
  float offsetFactor = 1.2f;
  bool showOriginal = true;
  bool showSimplified = true;
  bool showCentroids = false;
  bool showBBox = false;
  bool showEdges = true;
  int colorMode = 0; // 0: aucune, 1: id_groupe, 2: erreur_sommet

  SimplificationResult lastResult;
};

void applyDisplayOptions(AppState &state) {
  float widthX = std::max(state.bmax.x - state.bmin.x, 1e-3f);
  float offsetX = state.sideBySide ? widthX * state.offsetFactor : 0.0f;

  if (state.inputMesh != nullptr) {
    state.inputMesh->setEnabled(state.showOriginal);
    state.inputMesh->resetTransform();
    state.inputMesh->setEdgeWidth(state.showEdges ? 1.0 : 0.0);
  }

  if (state.clusterQty != nullptr) {
    state.clusterQty->setEnabled(state.colorMode == 1);
  }
  if (state.errorQty != nullptr) {
    state.errorQty->setEnabled(state.colorMode == 2);
  }

  if (state.simplifiedMesh != nullptr) {
    bool hasFaces = !state.lastResult.simplifiedFaces.empty();
    state.simplifiedMesh->setEnabled(state.showSimplified && hasFaces);
    state.simplifiedMesh->resetTransform();
    state.simplifiedMesh->translate(glm::vec3(offsetX, 0.0f, 0.0f));
    state.simplifiedMesh->setEdgeWidth(state.showEdges ? 1.0 : 0.0);
  }

  if (state.centroidCloud != nullptr) {
    state.centroidCloud->setEnabled(state.showCentroids);
    state.centroidCloud->resetTransform();
    state.centroidCloud->translate(glm::vec3(offsetX, 0.0f, 0.0f));
  }

  if (state.bboxWireframe != nullptr) {
    state.bboxWireframe->setEnabled(state.showBBox);
  }
}

void runSimplification(AppState &state) {
  state.lastResult = simplifyMeshVertexClustering(
      state.vertices, state.faces, state.bmin, state.bmax, state.resolution);
  state.appliedResolution = state.resolution;

  // Mise à jour des quantités scalaires sur le maillage original
  state.clusterQty = state.inputMesh->addVertexScalarQuantity(
      "id_groupe", state.lastResult.vertexCluster);
  state.errorQty = state.inputMesh->addVertexScalarQuantity(
      "erreur_sommet", state.lastResult.vertexError);

  // Mise à jour du nuage de centroïdes
  if (!state.lastResult.simplifiedPoints.empty()) {
    state.centroidCloud = polyscope::registerPointCloud(
        "cell_centroids", state.lastResult.simplifiedPoints);
    state.centroidCloud->setPointRadius(0.008f);
  }

  // Mise à jour du maillage simplifié (remplace la structure du même nom)
  if (!state.lastResult.simplifiedFaces.empty()) {
    state.simplifiedMesh = polyscope::registerSurfaceMesh(
        "simplified mesh", state.lastResult.simplifiedPoints,
        state.lastResult.simplifiedFaces);
  } else if (state.simplifiedMesh != nullptr) {
    state.simplifiedMesh->setEnabled(false);
  }

  applyDisplayOptions(state);

  std::cout << "[R=" << state.appliedResolution << "] "
            << state.lastResult.simplifiedPoints.size() << "/"
            << state.vertices.size() << " sommets, "
            << state.lastResult.simplifiedFaces.size() << "/"
            << state.faces.size()
            << " faces | degenerees=" << state.lastResult.numDegenerate
            << " dupliquees=" << state.lastResult.numDuplicates
            << " | erreur moy=" << state.lastResult.meanError
            << " max=" << state.lastResult.maxError << " | "
            << state.lastResult.elapsedMs << " ms" << std::endl;
}

void drawUI(AppState &state) {
  ImGui::PushItemWidth(150);

  ImGui::Text("Parametres de simplification");
  ImGui::Separator();

  bool resChanged = ImGui::SliderInt("Resolution R", &state.resolution, 2, 128);
  ImGui::Checkbox("Mise a jour automatique", &state.autoUpdate);

  bool clicked = ImGui::Button("Relancer la simplification");
  if (clicked || (resChanged && state.autoUpdate)) {
    runSimplification(state);
  } else if (state.resolution != state.appliedResolution) {
    ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f),
                       "En attente (affichage actuel : R = %d)",
                       state.appliedResolution);
  }

  ImGui::Spacing();
  ImGui::Text("Affichage comparatif");
  ImGui::Separator();

  bool displayChanged = false;
  displayChanged |= ImGui::Checkbox("Afficher original", &state.showOriginal);
  displayChanged |=
      ImGui::Checkbox("Afficher simplifie", &state.showSimplified);
  displayChanged |= ImGui::Checkbox("Affichage cote a cote", &state.sideBySide);
  if (state.sideBySide) {
    displayChanged |=
        ImGui::SliderFloat("Espacement X", &state.offsetFactor, 1.0f, 2.0f);
  }
  displayChanged |= ImGui::Checkbox("Afficher les aretes", &state.showEdges);
  displayChanged |=
      ImGui::Checkbox("Afficher centroides", &state.showCentroids);
  displayChanged |= ImGui::Checkbox("Afficher bounding box", &state.showBBox);

  displayChanged |= ImGui::RadioButton("Sans couleur", &state.colorMode, 0);
  ImGui::SameLine();
  displayChanged |= ImGui::RadioButton("Groupes", &state.colorMode, 1);
  ImGui::SameLine();
  displayChanged |= ImGui::RadioButton("Erreur", &state.colorMode, 2);

  if (displayChanged) {
    applyDisplayOptions(state);
  }

  if (ImGui::Button("Recadrer la camera")) {
    polyscope::view::resetCameraToHomeView();
  }

  ImGui::Spacing();
  ImGui::Text("Comparaison (R = %d | cellule = %.5f)", state.appliedResolution,
              state.lastResult.cellSize);
  ImGui::Separator();

  const std::size_t origV = state.vertices.size();
  const std::size_t origF = state.faces.size();
  const std::size_t simpV = state.lastResult.simplifiedPoints.size();
  const std::size_t simpF = state.lastResult.simplifiedFaces.size();

  float redV =
      (origV > 0) ? 100.0f * (1.0f - static_cast<float>(simpV) / origV) : 0.0f;
  float redF =
      (origF > 0) ? 100.0f * (1.0f - static_cast<float>(simpF) / origF) : 0.0f;

  ImGui::Text("Sommets    : %zu -> %zu (reduction : %.1f%%)", origV, simpV,
              redV);
  ImGui::Text("Faces      : %zu -> %zu (reduction : %.1f%%)", origF, simpF,
              redF);
  ImGui::Text("Supprimees : %zu degenerees, %zu dupliquees",
              state.lastResult.numDegenerate, state.lastResult.numDuplicates);
  ImGui::Text("Erreur pts : moy = %.5f | max = %.5f",
              state.lastResult.meanError, state.lastResult.maxError);
  ImGui::Text("Calcul     : %.2f ms", state.lastResult.elapsedMs);

  if (simpF == 0) {
    ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f),
                       "Aucune face valide restante a cette resolution.");
  }

  ImGui::PopItemWidth();
}

int main(int argc, char **argv) {
  polyscope::options::autocenterStructures = true;
  polyscope::view::windowWidth = 1024;
  polyscope::view::windowHeight = 1024;

  polyscope::init();

  AppState state;
  readOBJ("../data/mesh/bunny.obj", state.vertices, state.faces);

  state.inputMesh =
      polyscope::registerSurfaceMesh("input mesh", state.vertices, state.faces);
  state.inputMesh->resetTransform();
  printMeshInfo(*state.inputMesh);

  computeBoundingBox(state.vertices, state.bmin, state.bmax);
  state.bboxWireframe =
      registerBoundingBoxWireframe("bbox", state.bmin, state.bmax);

  // Première simplification au lancement (R = 25)
  runSimplification(state);

  polyscope::state::userCallback = [&state]() { drawUI(state); };
  polyscope::show();

  return 0;
}
