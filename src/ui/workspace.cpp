// Interactive canvas / output view with the videomapping tools.
#include "app.h"
#include "engine/compositor.h"
#include "ui/palette.h"
#include "ui/ui.h"

#include <imgui.h>
#include <imgui_internal.h>

#include <algorithm>
#include <cmath>

namespace lumen {

namespace {

constexpr float kHandle = 7.0f;   // handle half-size (screen px)
constexpr float kPick = 16.0f;    // pick radius (screen px)

float dist(ImVec2 a, ImVec2 b) { return std::hypot(a.x - b.x, a.y - b.y); }

std::vector<Vec2> warpOutline(const Warp &w, int perEdge = 12) {
  std::vector<Vec2> pts;
  for (int i = 0; i < perEdge; ++i) pts.push_back(w.map(float(i) / float(perEdge), 0));
  for (int i = 0; i < perEdge; ++i) pts.push_back(w.map(1, float(i) / float(perEdge)));
  for (int i = 0; i < perEdge; ++i) pts.push_back(w.map(1 - float(i) / float(perEdge), 1));
  for (int i = 0; i < perEdge; ++i) pts.push_back(w.map(0, 1 - float(i) / float(perEdge)));
  return pts;
}

float distToSegment(Vec2 p, Vec2 a, Vec2 b) {
  Vec2 ab = b - a, ap = p - a;
  float len2 = ab.x * ab.x + ab.y * ab.y;
  float t = len2 > 0 ? std::clamp((ap.x * ab.x + ap.y * ab.y) / len2, 0.0f, 1.0f) : 0.0f;
  return (p - (a + ab * t)).length();
}

void handle(ImDrawList *dl, ImVec2 p, ImU32 col, bool selected, bool round = false) {
  float r = selected ? kHandle + 2 : kHandle;
  if (round) {
    dl->AddCircleFilled(p, r * 0.7f, selected ? IM_COL32(255, 255, 255, 255) : IM_COL32(20, 20, 20, 220));
    dl->AddCircle(p, r * 0.7f, col, 0, 2);
  } else {
    dl->AddRectFilled({p.x - r, p.y - r}, {p.x + r, p.y + r},
                      selected ? IM_COL32(255, 255, 255, 255) : IM_COL32(20, 20, 20, 220));
    dl->AddRect({p.x - r, p.y - r}, {p.x + r, p.y + r}, col, 0, 0, 2);
  }
}

} // namespace

// Rows and columns of a mesh warp, following its curves (sampled through the warp).
static void drawMeshGrid(ImDrawList *dl, const Warp &w, const std::function<ImVec2(Vec2)> &toScreen, ImU32 col) {
  const int n = 8; // segments per cell
  for (int r = 0; r < w.meshRows; ++r) {
    float v = float(r) / float(w.meshRows - 1);
    int steps = (w.meshCols - 1) * n;
    for (int k = 0; k < steps; ++k)
      dl->AddLine(toScreen(w.map(float(k) / float(steps), v)), toScreen(w.map(float(k + 1) / float(steps), v)), col, 1.2f);
  }
  for (int c = 0; c < w.meshCols; ++c) {
    float u = float(c) / float(w.meshCols - 1);
    int steps = (w.meshRows - 1) * n;
    for (int k = 0; k < steps; ++k)
      dl->AddLine(toScreen(w.map(u, float(k) / float(steps))), toScreen(w.map(u, float(k + 1) / float(steps))), col, 1.2f);
  }
}

bool Workspace::editMask(Mask &m, int &point, const std::function<ImVec2(Vec2)> &toScreen, Vec2 mouse,
                         float ppu, ImDrawList *dl, ImU32 col, int base) {
  ImGuiIO &io = ImGui::GetIO();
  bool hovered = ImGui::IsItemHovered();
  bool clicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !io.KeyAlt;
  bool rclicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);
  // Alt+click (without dragging, Alt+drag pans) turns a point into a curve and back.
  bool altClick = hovered && io.KeyAlt && ImGui::IsMouseReleased(ImGuiMouseButton_Left) &&
                  io.MouseDragMaxDistanceSqr[0] < 9;
  bool changed = false;
  m.ensureTangents();
  size_t n = m.points.size();
  if (point >= int(n)) point = -1;

  // Handles of the selected curve point.
  int nearHandle = -1; // 0 in, 1 out
  if (point >= 0 && m.isBezier(size_t(point))) {
    Vec2 pt = m.points[size_t(point)];
    ImVec2 a = toScreen(pt + m.tanIn[size_t(point)]), b = toScreen(pt + m.tanOut[size_t(point)]), c = toScreen(pt);
    dl->AddLine(a, c, IM_COL32(255, 255, 255, 160));
    dl->AddLine(c, b, IM_COL32(255, 255, 255, 160));
    dl->AddCircleFilled(a, 4, IM_COL32(255, 255, 255, 230));
    dl->AddCircleFilled(b, 4, IM_COL32(255, 255, 255, 230));
    if (dist(io.MousePos, a) < kPick) nearHandle = 0;
    if (dist(io.MousePos, b) < kPick) nearHandle = 1;
  }
  int nearIdx = -1;
  float bestD = kPick;
  for (size_t i = 0; i < n; ++i) {
    float d = dist(io.MousePos, toScreen(m.points[i]));
    if (d < bestD) { bestD = d; nearIdx = int(i); }
  }
  // The point under the mouse lights up before the click.
  const int hot = hovered && !dragging_ ? nearIdx : -1;
  if (hot >= 0 || (hovered && !dragging_ && nearHandle >= 0)) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
  for (size_t i = 0; i < n; ++i) handle(dl, toScreen(m.points[i]), col, point == int(i) || hot == int(i), !m.isBezier(i));
  // Right click (or Alt+click) on a point: curve (bezier) <-> corner.
  if ((altClick || rclicked) && nearIdx >= 0) {
    size_t i = size_t(nearIdx);
    if (m.isBezier(i)) {
      m.tanIn[i] = m.tanOut[i] = {};
    } else if (n >= 2) {
      Vec2 d = (m.points[(i + 1) % n] - m.points[(i + n - 1) % n]) * (1.0f / 6.0f);
      m.tanIn[i] = d * -1.0f;
      m.tanOut[i] = d;
    }
    point = nearIdx;
    changed = true;
  }
  if (rclicked) {
    // handled above: points are removed with the button of the mask panel (or Delete)
  } else if (clicked) {
    if (nearHandle >= 0) {
      dragging_ = true;
      dragKind_ = base + 2 + nearHandle;
    } else if (nearIdx >= 0) {
      point = nearIdx;
      grab_ = m.points[size_t(nearIdx)] - mouse;
      dragging_ = true;
      dragKind_ = base;
    } else if ((io.KeyCtrl || !maskAddPoints) && n >= 3 && pointInPolygon(mouse, maskOutline(m))) {
      // Drag inside the mask moves all of it ("Adicionar pontos" off; Ctrl+drag always).
      dragging_ = true;
      dragKind_ = base + 1;
      dragLast_ = mouse;
    } else if (!maskAddPoints && n >= 3) {
      point = -1; // "Adicionar pontos" off: a click away from the points only deselects
    } else {
      // Insert on the closest edge if the click is near one, else append.
      int at = int(n);
      if (n >= 3) {
        float best = kPick / ppu;
        for (size_t i = 0; i < n; ++i) {
          float d = distToSegment(mouse, m.points[i], m.points[(i + 1) % n]);
          if (d < best) { best = d; at = int(i) + 1; }
        }
      }
      m.points.insert(m.points.begin() + at, mouse);
      grab_ = {0, 0};
      m.tanIn.insert(m.tanIn.begin() + at, Vec2{});
      m.tanOut.insert(m.tanOut.begin() + at, Vec2{});
      point = at;
      dragging_ = true;
      dragKind_ = base;
      changed = true;
    }
  }
  if (dragging_ && point >= 0 && point < int(m.points.size())) {
    size_t i = size_t(point);
    if (dragKind_ == base) {
      const Vec2 at = mouse + grab_;
      Vec2 target = at;
      // Shift: a straight line to a neighbour point (horizontal, vertical or
      // 45°, measured on screen: an output's 0..1 is not square).
      if (io.KeyShift && m.points.size() >= 2) {
        const size_t cnt = m.points.size();
        const ImVec2 o0 = toScreen({0, 0}), ox = toScreen({1, 0}), oy = toScreen({0, 1});
        const float sx = ox.x - o0.x, sy = oy.y - o0.y;
        const ImVec2 ms = toScreen(at);
        float best = 1e30f;
        size_t from = i;
        for (size_t q : {(i + cnt - 1) % cnt, (i + 1) % cnt}) {
          if (q == i || std::fabs(sx) < 1e-6f || std::fabs(sy) < 1e-6f) continue;
          Vec2 c = constrain45(m.points[q], at, sx, sy);
          ImVec2 cs = toScreen(c);
          float d = std::hypot(cs.x - ms.x, cs.y - ms.y);
          if (d < best) {
            best = d;
            from = q;
            target = c;
          }
        }
        if (from != i) dl->AddLine(toScreen(m.points[from]), toScreen(target), IM_COL32(255, 220, 60, 220), 1.5f);
      }
      m.points[i] = target;
      changed = true;
    } else if (dragKind_ == base + 2 || dragKind_ == base + 3) {
      // Handles move symmetrically; Shift moves one alone (a sharp curve).
      Vec2 d = mouse - m.points[i];
      Vec2 &self = dragKind_ == base + 2 ? m.tanIn[i] : m.tanOut[i];
      Vec2 &other = dragKind_ == base + 2 ? m.tanOut[i] : m.tanIn[i];
      self = d;
      if (!io.KeyShift) other = d * -1.0f;
      changed = true;
    }
  }
  if (dragging_ && dragKind_ == base + 1 && (io.MouseDelta.x != 0 || io.MouseDelta.y != 0)) {
    // The move in the mask's own units (an output's 0..1 is not square on screen).
    Vec2 d = mouse - dragLast_;
    dragLast_ = mouse;
    for (auto &pt : m.points) pt += d;
    changed = true;
  }
  return changed;
}

// ---- Magnet (snapping) for moving and scaling slices.
constexpr float kSnapPx = 10; // attraction distance, in screen pixels
struct Box {
  float x0 = 1e30f, y0 = 1e30f, x1 = -1e30f, y1 = -1e30f;
  void add(Vec2 v) { x0 = std::min(x0, v.x); y0 = std::min(y0, v.y); x1 = std::max(x1, v.x); y1 = std::max(y1, v.y); }
};

static Box warpBox(const Warp &w) {
  Box b;
  for (auto &v : warpOutline(w)) b.add(v);
  return b;
}

// Edges and centres the magnet snaps to: the canvas, its outputs and the other
// slices (all of the moving layer's when sliceIdx < 0, else all but that one).
static void snapTargets(const Project &p, int canvas, int layerId, int sliceIdx, std::vector<float> &xs,
                        std::vector<float> &ys) {
  float W = float(p.canvasWidth(canvas)), H = float(p.canvasHeight(canvas));
  xs = {0, W * 0.5f, W};
  ys = {0, H * 0.5f, H};
  for (auto &o : p.outputs)
    if (o.enabled && o.canvasId == canvas) {
      xs.insert(xs.end(), {o.srcX, o.srcX + o.srcW});
      ys.insert(ys.end(), {o.srcY, o.srcY + o.srcH});
    }
  for (auto &l : p.layers) {
    if (!l.visible || l.canvasId != canvas) continue;
    for (size_t si = 0; si < l.slices.size(); ++si) {
      if (l.id == layerId && (sliceIdx < 0 || int(si) == sliceIdx)) continue;
      Warp tw = transformedWarp(l, l.slices[si]);
      Box b = warpBox(tw);
      xs.insert(xs.end(), {b.x0, (b.x0 + b.x1) * 0.5f, b.x1});
      ys.insert(ys.end(), {b.y0, (b.y0 + b.y1) * 0.5f, b.y1});
      for (const Vec2 &c : tw.corners) { // perspective slices: their corners, not only their box
        xs.push_back(c.x);
        ys.push_back(c.y);
      }
    }
  }
}

// Adds to `shift` what puts the nearest of `features` (+ shift) on a target closer
// than `thr`; returns that target (NAN: none).
static float snapAxis(const std::vector<float> &features, const std::vector<float> &targets, float thr, float &shift) {
  float best = thr, hit = NAN, adj = 0;
  for (float f : features)
    for (float t : targets) {
      float d = std::fabs(t - (f + shift));
      if (d < best) { best = d; hit = t; adj = t - (f + shift); }
    }
  shift += adj;
  return hit;
}

// Moves a dragged point (corner, mesh point) onto the nearest target on each axis.
static Vec2 snapPoint(Vec2 pt, const std::vector<float> &xs, const std::vector<float> &ys, float thr, float &guideX,
                      float &guideY) {
  float dx = 0, dy = 0;
  guideX = snapAxis({pt.x}, xs, thr, dx);
  guideY = snapAxis({pt.y}, ys, thr, dy);
  return {pt.x + dx, pt.y + dy};
}

void Workspace::beginWarpDrag(const Layer &l, Vec2 mouseCanvas) {
  dragWarps_.clear();
  dragLayerId_ = l.id;
  for (auto &sl : l.slices) dragWarps_.push_back(sl.warp);
  dragPos_ = l.transform.position;
  dragMouse_ = mouseCanvas;
}

void Workspace::restoreWarpDrag(Layer &l) const {
  if (dragWarps_.size() != l.slices.size()) return;
  for (size_t i = 0; i < l.slices.size(); ++i) l.slices[i].warp = dragWarps_[i];
  l.transform.position = dragPos_;
}

void Workspace::fit(ImVec2 avail, float cw, float ch) {
  zoom_ = std::min(avail.x / cw, avail.y / ch) * 0.94f;
  pan_ = {(avail.x - cw * zoom_) * 0.5f, (avail.y - ch * zoom_) * 0.5f};
}

void Workspace::draw(App &app, ImVec2 size) {
  Engine &e = app.engine;
  Project &p = e.project;
  OutputConfig *viewOut = viewOutputId >= 0 ? p.output(viewOutputId) : nullptr;
  if (!viewOut) viewOutputId = -1;

  // ---- header: view selector
  ImGui::SetNextItemWidth(200);
  if (!p.hasCanvas(viewCanvas)) viewCanvas = 0;
  std::string viewName = viewOut ? T("Saída: ") + viewOut->name : p.canvasLabel(viewCanvas);
  bool refit = false;
  if (lockView && lastView_ != viewOutputId) refit = true; // switched output in the embedded view
  if (lockView) lastView_ = viewOutputId;
  if (lockView) {
    ImGui::TextDisabled("%s", viewName.c_str());
  } else if (ImGui::BeginCombo("##view", viewName.c_str())) {
    for (int id : p.canvasIds())
      if (ImGui::Selectable((p.canvasLabel(id) + "##cv" + std::to_string(id)).c_str(), !viewOut && viewCanvas == id)) {
        viewOutputId = -1;
        viewCanvas = id;
        refit = true;
      }
    ImGui::Separator();
    for (auto &o : p.outputs)
      if (ImGui::Selectable((T("Saída: ") + o.name).c_str(), viewOutputId == o.id)) {
        viewOutputId = o.id;
        app.sel.outputId = o.id;
        refit = true;
      }
    ImGui::EndCombo();
  }
  // Narrow panel: the button goes to the next line, the hint is cut with "...".
  ImGui::SameLine();
  if (ImGui::GetContentRegionAvail().x < ImGui::CalcTextSize(T("Enquadrar (F)")).x + 60) ImGui::NewLine();
  if (ImGui::Button(T("Enquadrar (F)"))) refit = true;
  ImGui::SameLine();
  ImGui::TextDisabled("%.0f%%", zoom_ * 100);
  ImGui::SameLine();
  const char *hints[] = {T("Clique para selecionar · arraste para mover a fatia (Shift: layer inteira)"),
                         T("Arraste os cantos para encaixar a imagem na superfície"),
                         T("Arraste os pontos da malha para curvar a imagem · duplo clique adiciona linha e coluna"),
                         T("Clique adiciona ponto · arraste move (Shift: linha reta) · botão direito: arredondar / reto · Alt+clique: curva · arraste dentro: move a máscara (com Adicionar pontos ligado: Ctrl+arraste)"),
                         T("LED: clique numa fita · arraste os cantos ou o meio para posicionar sobre a imagem"),
                         T("Arraste os cantos para mudar o tamanho (Shift: livre) · os lados esticam · o meio move · logo fora de um canto gira"),
                         T("Mão: arraste para mover a vista (nada é editado) · roda do mouse: zoom")};
  if (float hw = ImGui::GetContentRegionAvail().x; hw > 60) {
    ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::Dummy({hw, ImGui::GetTextLineHeight()});
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), at, {at.x + hw, at.y + ImGui::GetTextLineHeight()},
                              at.x + hw, at.x + hw, hints[int(tool)], nullptr, nullptr);
    ImGui::PopStyleColor();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", hints[int(tool)]);
  } else {
    ImGui::NewLine();
  }
  viewOut = viewOutputId >= 0 ? p.output(viewOutputId) : nullptr;

  ImVec2 avail = ImGui::GetContentRegionAvail();
  if (avail.x < 50 || avail.y < 50) return;

  if (!viewOut && lastCanvas_ != viewCanvas) refit = true;
  lastCanvas_ = viewCanvas;
  float cw = float(p.canvasWidth(viewCanvas)), ch = float(p.canvasHeight(viewCanvas));
  if (viewOut) {
    auto mons = OutputManager::monitors();
    if (viewOut->monitor >= 0 && viewOut->monitor < int(mons.size())) {
      cw = float(mons[size_t(viewOut->monitor)].w);
      ch = float(mons[size_t(viewOut->monitor)].h);
    } else {
      cw = float(viewOut->winW);
      ch = float(viewOut->winH);
    }
  }
  // The panels settle (docking, window size) in the first frames after opening: while
  // the view was not zoomed or moved by hand, it follows the panel size and stays framed.
  bool resized = autoFit_ && (std::fabs(avail.x - fitAvail_.x) > 0.5f || std::fabs(avail.y - fitAvail_.y) > 0.5f);
  if (!fitted_ || refit || fitRequested || resized) {
    if (refit || fitRequested) autoFit_ = true;
    fit(avail, cw, ch);
    fitAvail_ = avail;
    fitted_ = true;
    fitRequested = false;
  }

  ImVec2 base = ImGui::GetCursorScreenPos();
  ImGui::InvisibleButton("##ws", avail, ImGuiButtonFlags_MouseButtonLeft |
                                            ImGuiButtonFlags_MouseButtonRight |
                                            ImGuiButtonFlags_MouseButtonMiddle);
  bool hovered = ImGui::IsItemHovered();
  ImGuiIO &io = ImGui::GetIO();
  ImDrawList *dl = ImGui::GetWindowDrawList();
  dl->PushClipRect(base, {base.x + avail.x, base.y + avail.y}, true);
  dl->AddRectFilled(base, {base.x + avail.x, base.y + avail.y}, IM_COL32(14, 14, 16, 255));

  // ---- zoom & pan
  if (hovered && io.MouseWheel != 0) {
    ImVec2 m{io.MousePos.x - base.x, io.MousePos.y - base.y};
    float old = zoom_;
    zoom_ = std::clamp(zoom_ * std::pow(1.15f, io.MouseWheel), 0.02f, 20.0f);
    autoFit_ = false;
    pan_.x = m.x - (m.x - pan_.x) * (zoom_ / old);
    pan_.y = m.y - (m.y - pan_.y) * (zoom_ / old);
  }
  bool panning = ImGui::IsMouseDragging(ImGuiMouseButton_Middle) ||
                 ((io.KeyAlt || tool == Tool::Hand) && ImGui::IsMouseDragging(ImGuiMouseButton_Left));
  if (tool == Tool::Hand && hovered) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  if (ImGui::IsItemActive() && panning) {
    pan_.x += io.MouseDelta.x;
    pan_.y += io.MouseDelta.y;
    autoFit_ = false;
  }

  ImVec2 origin{base.x + pan_.x, base.y + pan_.y};
  ImVec2 contentMax{origin.x + cw * zoom_, origin.y + ch * zoom_};

  if (!viewOut) {
    dl->AddImage(ImTextureID(intptr_t(e.canvasTexture(viewCanvas).id())), origin, contentMax, {0, 1}, {1, 0});
    dl->AddRect(origin, contentMax, IM_COL32(90, 90, 95, 255));
    drawCanvasOverlay(app, dl, origin, zoom_);
  } else {
    int pw = std::clamp(int(cw), 16, 3840), ph = std::clamp(int(ch), 16, 2160);
    preview_.resize(pw, ph);
    int index = 0;
    for (size_t i = 0; i < p.outputs.size(); ++i)
      if (p.outputs[i].id == viewOut->id) index = int(i);
    app.outputs.renderPreview(p, *viewOut, index, e.canvasTexture(viewOut->canvasId), preview_, e.mesh, e.time(), false);
    dl->AddImage(ImTextureID(intptr_t(preview_.texture().id())), origin, contentMax, {0, 1}, {1, 0});
    dl->AddRect(origin, contentMax, IM_COL32(90, 90, 95, 255));
    drawOutputOverlay(app, dl, origin, {cw * zoom_, ch * zoom_});
  }
  dl->PopClipRect();
}

void Workspace::drawCanvasOverlay(App &app, ImDrawList *dl, ImVec2 origin, float scale) {
  Project &p = app.engine.project;
  ImGuiIO &io = ImGui::GetIO();
  auto toScreen = [&](Vec2 v) { return ImVec2{origin.x + v.x * scale, origin.y + v.y * scale}; };
  auto toCanvas = [&](ImVec2 s) { return Vec2{(s.x - origin.x) / scale, (s.y - origin.y) / scale}; };
  bool hovered = ImGui::IsItemHovered();
  bool clicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !io.KeyAlt && tool != Tool::Hand;
  ImVec2 mouse = io.MousePos;
  Vec2 mc = toCanvas(mouse);

  // Output regions (useful for multi-projector layouts).
  for (auto &o : p.outputs) {
    if (!o.enabled || o.canvasId != viewCanvas) continue;
    ImVec2 a = toScreen({o.srcX, o.srcY}), b = toScreen({o.srcX + o.srcW, o.srcY + o.srcH});
    dl->AddRect(a, b, pal::u32(pal::kCyan, 110), 0, 0, 1.0f);
    dl->AddText({a.x + 4, a.y + 2}, pal::u32(pal::kCyan, 160), o.name.c_str());
    // Its extra slices (parts of the canvas placed elsewhere on the same projector).
    for (const OutputSlice &sl : o.slices) {
      if (!sl.enabled) continue;
      ImVec2 sa = toScreen({sl.srcX, sl.srcY}), sb = toScreen({sl.srcX + sl.srcW, sl.srcY + sl.srcH});
      dl->AddRect(sa, sb, pal::u32(pal::kCyan, 110), 0, 0, 1);
      std::string label = o.name + " · " + sl.name;
      dl->AddText({sa.x + 4, sb.y - 18}, pal::u32(pal::kCyan, 150), label.c_str());
    }
  }

  // Outlines of every slice; selected layer drawn on top.
  Layer *sel = p.layer(app.sel.layerId);
  if (sel && sel->canvasId != viewCanvas) sel = nullptr; // selected layer lives on another canvas
  for (auto it = p.layers.rbegin(); it != p.layers.rend(); ++it) {
    if (&*it == sel || !it->visible || it->canvasId != viewCanvas) continue;
    for (auto &s : it->slices) {
      auto pts = warpOutline(transformedWarp(*it, s));
      std::vector<ImVec2> sp;
      for (auto &v : pts) sp.push_back(toScreen(v));
      dl->AddPolyline(sp.data(), int(sp.size()), IM_COL32(255, 255, 255, 40), ImDrawFlags_Closed, 1);
    }
  }

  // Surfaces (shared mappings) in their colour, with their name.
  for (auto &sf : p.surfaces) {
    auto pts = warpOutline(sf.warp);
    std::vector<ImVec2> sp;
    for (auto &v : pts) sp.push_back(toScreen(v));
    ImU32 col = ImGui::GetColorU32(ImVec4(sf.color.r, sf.color.g, sf.color.b, 0.55f));
    dl->AddPolyline(sp.data(), int(sp.size()), col, ImDrawFlags_Closed, 1.5f);
    ImVec2 c = toScreen(sf.warp.center());
    dl->AddText({c.x - ImGui::CalcTextSize(sf.name.c_str()).x * 0.5f, c.y - 7}, col, sf.name.c_str());
  }

  // ---- end of drag
  if (dragging_ && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) dragging_ = false;
  // Another layer selected during the drag (OSC /selectLayer, a click in the
  // layer list): the drag ends here instead of pasting this layer's slices
  // and position onto that one.
  if (!dragWarps_.empty() && app.sel.layerId != dragLayerId_) {
    dragging_ = false;
    dragWarps_.clear();
  }

  if (drawLedOverlay(app, dl, origin, scale)) return;

  // ---- selection by click (Select tool, or clicking outside the current layer)
  auto pickLayer = [&](Vec2 c, int &sliceOut) -> Layer * {
    // The slice already selected wins when it is under the click: a copy on
    // top of its original (Duplicar) can then be dragged away.
    if (Layer *cur = p.layer(app.sel.layerId); cur && cur->visible && cur->canvasId == viewCanvas &&
        app.sel.slice >= 0 && app.sel.slice < int(cur->slices.size()) &&
        pointInPolygon(c, warpOutline(transformedWarp(*cur, cur->slices[size_t(app.sel.slice)])))) {
      sliceOut = app.sel.slice;
      return cur;
    }
    for (auto &l : p.layers) { // front-most first
      if (!l.visible || l.canvasId != viewCanvas) continue;
      for (int si = int(l.slices.size()) - 1; si >= 0; --si) // the last slice is drawn on top
        if (pointInPolygon(c, warpOutline(transformedWarp(l, l.slices[size_t(si)])))) {
          sliceOut = si;
          return &l;
        }
    }
    return nullptr;
  };

  if (sel) {
    app.sel.slice = std::clamp(app.sel.slice, 0, int(sel->slices.size()) - 1);
    Slice &slice = sel->slices[size_t(app.sel.slice)];
    Warp tw = transformedWarp(*sel, slice);

    // Selected layer outlines.
    for (size_t si = 0; si < sel->slices.size(); ++si) {
      auto pts = warpOutline(transformedWarp(*sel, sel->slices[si]));
      std::vector<ImVec2> sp;
      for (auto &v : pts) sp.push_back(toScreen(v));
      bool active = int(si) == app.sel.slice;
      dl->AddPolyline(sp.data(), int(sp.size()), active ? pal::u32(pal::kCyan) : pal::u32(pal::kCyan, 110),
                      ImDrawFlags_Closed, active ? 2.0f : 1.0f);
    }
    // Masks of the selected layer.
    for (size_t mi = 0; mi < sel->masks.size(); ++mi) {
      const Mask &m = sel->masks[mi];
      if (m.points.empty()) continue;
      std::vector<ImVec2> sp;
      for (auto &v : maskOutline(m)) sp.push_back(toScreen(v));
      bool active = int(mi) == app.sel.mask && tool == Tool::Mask;
      ImU32 col = pal::u32(m.subtract ? pal::Rgb{200, 50, 150} : pal::kMagenta, active ? 255 : 120); // hide: darker
      dl->AddPolyline(sp.data(), int(sp.size()), col, ImDrawFlags_Closed, active ? 2.0f : 1.0f);
    }

    // Snap guides of this frame (canvas units), drawn after the tools.
    float guideX = NAN, guideY = NAN;
    // Slice move (Shift: the whole layer), from where the drag started, with the magnet.
    auto moveDrag = [&] {
      Layer *l = p.layer(app.sel.layerId);
      if (!l || dragWarps_.size() != l->slices.size() || !ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0)) return;
      const int si = io.KeyShift ? -1 : std::clamp(app.sel.slice, 0, int(l->slices.size()) - 1);
      restoreWarpDrag(*l);
      Vec2 d = mc - dragMouse_;
      if (snap != io.KeyCtrl) {
        Box b;
        for (size_t k = 0; k < l->slices.size(); ++k)
          if (si < 0 || int(k) == si) {
            Box sb = warpBox(transformedWarp(*l, l->slices[k]));
            b.add({sb.x0, sb.y0});
            b.add({sb.x1, sb.y1});
          }
        std::vector<float> xs, ys;
        snapTargets(p, viewCanvas, l->id, si, xs, ys);
        float thr = kSnapPx / scale;
        guideX = snapAxis({b.x0, (b.x0 + b.x1) * 0.5f, b.x1}, xs, thr, d.x);
        guideY = snapAxis({b.y0, (b.y0 + b.y1) * 0.5f, b.y1}, ys, thr, d.y);
      }
      Vec2 ld = layerDelta(*l, d);
      keepInPlace(*l, [&] {
        for (size_t k = 0; k < l->slices.size(); ++k)
          if (si < 0 || int(k) == si) l->slices[k].warp.translate(ld);
      });
      app.edited();
    };

    switch (tool) {
    case Tool::Hand: break; // only moves the view
    case Tool::Led: break; // handled by drawLedOverlay
    case Tool::Select: {
      if (clicked) {
        int si = 0;
        if (Layer *hit = pickLayer(mc, si)) {
          app.sel.layerId = hit->id;
          app.sel.slice = si;
          app.sel.inspector = Inspector::Layer;
          dragging_ = true;
          dragKind_ = 3;
          beginWarpDrag(*hit, mc);
        }
      }
      if (dragging_ && dragKind_ == 3) moveDrag();
      break;
    }
    case Tool::Scale: {
      // Box around the slice (in the layer's space, drawn through its transform):
      // corners scale proportionally (Shift: free), sides stretch one way.
      const Box lb = warpBox(slice.warp);
      Slice box;
      box.warp.setRect({lb.x0, lb.y0}, {lb.x1 - lb.x0, lb.y1 - lb.y0});
      Warp bw = transformedWarp(*sel, box);
      ImVec2 hs[8];
      for (int k = 0; k < 4; ++k) hs[k] = toScreen(bw.corners[size_t(k)]);
      for (int k = 0; k < 4; ++k)
        hs[4 + k] = {(hs[k].x + hs[(k + 1) % 4].x) * 0.5f, (hs[k].y + hs[(k + 1) % 4].y) * 0.5f};
      dl->AddPolyline(hs, 4, pal::u32(pal::kYellow), ImDrawFlags_Closed, 1.5f);
      // Turning: grabbed just outside a corner (past its square, off the box),
      // around the layer's pivot. The layer's own rotation (Propriedades →
      // Layer → Rotação), so the number there and the timeline follow it.
      const ImVec2 pivotS = toScreen(layerPivot(*sel) + sel->transform.position);
      const std::vector<Vec2> boxPoly(bw.corners.begin(), bw.corners.end());
      int turnHover = -1;
      if (((hovered && !dragging_) || clicked) && !pointInPolygon(mc, boxPoly)) {
        float bestT = 34;
        for (int k = 0; k < 4; ++k)
          if (float d = dist(mouse, hs[k]); d >= kPick && d < bestT) { bestT = d; turnHover = k; }
      }
      const bool turning = dragging_ && dragKind_ == 15;
      for (int k = 0; k < 4; ++k) { // the turning zone: a faint ring, bright under the mouse
        const bool hot = k == turnHover || (turning && turnCorner_ == k);
        dl->AddCircle(hs[k], 24, pal::u32(pal::kYellow, hot ? 230 : 45), 0, hot ? 2.5f : 1.0f);
      }
      int best = -1;
      if ((hovered && !dragging_) || clicked) {
        float bestD = kPick;
        for (int k = 0; k < 8; ++k)
          if (float d = dist(mouse, hs[k]); d < bestD) { bestD = d; best = k; }
      }
      if (best < 0 && turnHover >= 0 && !dragging_) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImGui::SetTooltip("%s", T("Girar (Shift: de 15 em 15°)"));
      }
      for (int k = 0; k < 8; ++k)
        handle(dl, hs[k], pal::u32(pal::kYellow), (dragging_ && dragKind_ == 8 && scaleHandle_ == k) || best == k);
      if (clicked) {
        if (best < 0 && turnHover >= 0) {
          turnCorner_ = turnHover;
          turnFrom_ = sel->transform.rotation;
          turnMouse0_ = std::atan2(mouse.y - pivotS.y, mouse.x - pivotS.x);
          dragging_ = true;
          dragKind_ = 15;
        } else if (best >= 0) {
          scaleHandle_ = best;
          dragging_ = true;
          dragKind_ = 8;
          beginWarpDrag(*sel, mc);
        } else if (pointInPolygon(mc, warpOutline(tw))) {
          dragging_ = true;
          dragKind_ = 3;
          beginWarpDrag(*sel, mc);
        } else {
          int si = 0;
          if (Layer *hit = pickLayer(mc, si)) {
            app.sel.layerId = hit->id;
            app.sel.slice = si;
          }
        }
      }
      if (dragging_ && dragKind_ == 3) moveDrag();
      if (dragging_ && dragKind_ == 15) {
        // Screen y points down: a growing angle turns clockwise, like the rotation.
        const float now = std::atan2(mouse.y - pivotS.y, mouse.x - pivotS.x);
        float r = turnFrom_ + (now - turnMouse0_) * 180.0f / 3.14159265f;
        r = std::remainder(r, 360.0f); // -180..180, what the Rotação field shows
        if (io.KeyShift) {
          r = std::round(r / 15.0f) * 15.0f;
        } else if (snap != io.KeyCtrl) { // the magnet: straight within 3°
          const float straight = std::round(r / 90.0f) * 90.0f;
          if (std::fabs(r - straight) < 3.0f) r = straight;
        }
        if (r <= -180.0f) r += 360.0f;
        if (r != sel->transform.rotation) {
          sel->transform.rotation = r;
          app.edited();
        }
        char deg[32];
        std::snprintf(deg, sizeof(deg), "%.1f°", r);
        dl->AddLine(pivotS, mouse, pal::u32(pal::kYellow, 120), 1.0f);
        dl->AddText({mouse.x + 16, mouse.y + 14}, IM_COL32(255, 255, 255, 240), deg);
      }
      if (dragging_ && dragKind_ == 8 && scaleHandle_ >= 0 && dragWarps_.size() == sel->slices.size()) {
        restoreWarpDrag(*sel);
        const int h = scaleHandle_;
        const bool onX = h < 4 || h == 5 || h == 7, onY = h < 4 || h == 4 || h == 6;
        Vec2 target = mc;
        if (snap != io.KeyCtrl) { // the dragged handle snaps on its own axes
          std::vector<float> xs, ys;
          snapTargets(p, viewCanvas, sel->id, app.sel.slice, xs, ys);
          float thr = kSnapPx / scale, dx = 0, dy = 0;
          if (onX) guideX = snapAxis({target.x}, xs, thr, dx);
          if (onY) guideY = snapAxis({target.y}, ys, thr, dy);
          target = {target.x + dx, target.y + dy};
        }
        Vec2 ml = untransform(*sel, target);
        const Box lb = warpBox(slice.warp); // the box where the drag started (warps restored above)
        const Vec2 hp[8] = {{lb.x0, lb.y0}, {lb.x1, lb.y0}, {lb.x1, lb.y1}, {lb.x0, lb.y1},
                            {(lb.x0 + lb.x1) * 0.5f, lb.y0}, {lb.x1, (lb.y0 + lb.y1) * 0.5f},
                            {(lb.x0 + lb.x1) * 0.5f, lb.y1}, {lb.x0, (lb.y0 + lb.y1) * 0.5f}};
        const Vec2 anchor = h < 4 ? hp[(h + 2) % 4] : hp[4 + (h - 2) % 4], from = hp[h];
        float fx = onX && std::fabs(from.x - anchor.x) > 1e-3f ? (ml.x - anchor.x) / (from.x - anchor.x) : 1;
        float fy = onY && std::fabs(from.y - anchor.y) > 1e-3f ? (ml.y - anchor.y) / (from.y - anchor.y) : 1;
        if (h < 4 && !io.KeyShift) {
          // Proportional scale: one factor for both axes. The axis the magnet caught
          // decides it, so that edge lands exactly on the guide (the other guide,
          // which can no longer be met, is not drawn).
          bool useX;
          if (!std::isnan(guideX) != !std::isnan(guideY)) useX = !std::isnan(guideX);
          else useX = std::fabs(fx - 1) > std::fabs(fy - 1);
          fx = fy = useX ? fx : fy;
          (useX ? guideY : guideX) = NAN;
        }
        auto notFlat = [](float f) { return std::fabs(f) < 0.02f ? (f < 0 ? -0.02f : 0.02f) : f; };
        fx = notFlat(fx);
        fy = notFlat(fy);
        keepInPlace(*sel, [&] { slice.warp.scaleAround(anchor, fx, fy); });
        app.edited();
      }
      break;
    }
    case Tool::Perspective: {
      // The corner under the mouse lights up before the click.
      int best = -1;
      if ((hovered && !dragging_) || clicked) {
        float bestD = kPick;
        for (int c = 0; c < 4; ++c)
          if (float d = dist(mouse, toScreen(tw.corners[size_t(c)])); d < bestD) { bestD = d; best = c; }
        if (best >= 0) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
      }
      for (int c = 0; c < 4; ++c) handle(dl, toScreen(tw.corners[size_t(c)]), pal::u32(pal::kCyan), app.sel.corner == c || best == c);
      if (clicked) {
        if (best >= 0) {
          app.sel.corner = best;
          grab_ = tw.corners[size_t(best)] - mc;
          dragging_ = true;
          dragKind_ = 1;
        } else if (pointInPolygon(mc, warpOutline(tw))) {
          dragging_ = true;
          dragKind_ = 3;
          beginWarpDrag(*sel, mc);
        } else {
          int si = 0;
          if (Layer *hit = pickLayer(mc, si)) {
            app.sel.layerId = hit->id;
            app.sel.slice = si;
          }
        }
      }
      if (dragging_ && dragKind_ == 1 && app.sel.corner >= 0) {
        const Vec2 at = mc + grab_;
        Vec2 target = at;
        if (snap != io.KeyCtrl) { // canvas, outputs, other slices and this slice's other corners
          std::vector<float> xs, ys;
          snapTargets(p, viewCanvas, sel->id, app.sel.slice, xs, ys);
          for (int c = 0; c < 4; ++c)
            if (c != app.sel.corner) {
              xs.push_back(tw.corners[size_t(c)].x);
              ys.push_back(tw.corners[size_t(c)].y);
            }
          target = snapPoint(at, xs, ys, kSnapPx / scale, guideX, guideY);
        }
        keepInPlace(*sel, [&] { slice.warp.corners[size_t(app.sel.corner)] = untransform(*sel, target); });
        app.edited();
      } else if (dragging_ && dragKind_ == 3) {
        moveDrag();
      }
      break;
    }
    case Tool::Mesh: {
      Warp &w = slice.warp;
      const int count = int(w.mesh.size());
      syncMeshSel(app, meshOwnerNow(app), count);
      auto pointAt = [&](int i) { return tw.meshPointDest(i % w.meshCols, i / w.meshCols); }; // canvas px
      // Grid lines through the control points, along the warp's curves.
      drawMeshGrid(dl, transformedWarp(*sel, slice), toScreen, pal::u32(pal::kCyan, 150));
      // The point under the mouse lights up before the click.
      int best = -1;
      if ((hovered && !dragging_) || clicked) {
        float bestD = kPick;
        for (int i = 0; i < count; ++i)
          if (float d = dist(mouse, toScreen(pointAt(i))); d < bestD) { bestD = d; best = i; }
        if (best >= 0) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
      }
      for (int i = 0; i < count; ++i) handle(dl, toScreen(pointAt(i)), pal::u32(pal::kCyan), meshSelected(app, i) || best == i, true);
      if (clicked) {
        switch (meshClick(app, best)) {
        case 1:
          grab_ = pointAt(app.sel.meshPoint) - mc;
          dragging_ = true;
          dragKind_ = 2;
          break;
        case 2: // the group: each point moves by the mouse's movement
          meshDragFrom_.clear();
          for (int i : meshSel_) meshDragFrom_.push_back(pointAt(i));
          meshDragMouse_ = mc;
          dragging_ = true;
          dragKind_ = 12;
          break;
        case 3: dragging_ = true; dragKind_ = 13; break;
        default: break;
        }
      }
      meshBox(app, dl, count, [&](int i) { return toScreen(pointAt(i)); });
      if (dragging_ && dragKind_ == 12 && meshDragFrom_.size() == meshSel_.size()) {
        const Vec2 d = mc - meshDragMouse_;
        for (size_t k = 0; k < meshSel_.size(); ++k)
          w.mesh[size_t(meshSel_[k])] = w.unmapPerspective(untransform(*sel, meshDragFrom_[k] + d));
        app.edited();
      }
      if (meshSel_.size() > 1)
        dl->AddText({origin.x + 8, origin.y + 26}, IM_COL32(255, 255, 255, 200),
                    (std::to_string(meshSel_.size()) + T(" pontos selecionados: arraste um deles ou use as setas para mover todos")).c_str());
      if (dragging_ && dragKind_ == 2 && app.sel.meshPoint >= 0 && app.sel.meshPoint < int(w.mesh.size())) {
        const Vec2 at = mc + grab_;
        Vec2 target = at;
        if (snap != io.KeyCtrl) { // also the other points of the same row and column
          std::vector<float> xs, ys;
          snapTargets(p, viewCanvas, sel->id, app.sel.slice, xs, ys);
          const int pr = app.sel.meshPoint / w.meshCols, pc = app.sel.meshPoint % w.meshCols;
          for (int r = 0; r < w.meshRows; ++r)
            for (int c = 0; c < w.meshCols; ++c)
              if ((r == pr) != (c == pc)) {
                Vec2 q = tw.meshPointDest(c, r);
                xs.push_back(q.x);
                ys.push_back(q.y);
              }
          target = snapPoint(at, xs, ys, kSnapPx / scale, guideX, guideY);
        }
        w.mesh[size_t(app.sel.meshPoint)] = w.unmapPerspective(untransform(*sel, target));
        app.edited();
      }
      // Double click: a new row and column of points through the click.
      if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        Vec2 uv;
        if (w.unmap(untransform(*sel, mc), uv) && w.insertLines(uv.x, uv.y)) {
          dragging_ = false;
          meshBand_ = false;
          app.sel.meshPoint = -1;
          app.edited();
        }
      }
      if (w.meshCols == 2 && w.meshRows == 2)
        dl->AddText({origin.x + 8, origin.y + 8}, IM_COL32(255, 255, 255, 200),
                    T("Duplo clique adiciona pontos, ou aumente a malha em Propriedades > Fatias"));
      else if (meshSel_.size() <= 1)
        dl->AddText({origin.x + 8, origin.y + 8}, IM_COL32(255, 255, 255, 170),
                    T("Shift/Ctrl+clique: vários pontos · arraste no vazio: seleção por área · Ctrl+A: todos"));
      break;
    }
    case Tool::Mask: {
      // A click on a mask selects it (the topmost one, of this layer or of
      // another layer of the canvas), unless it is a point of the mask being
      // edited or "Adicionar pontos" is drawing the current one.
      if (clicked && !io.KeyAlt) {
        bool onCurrentPoint = false;
        if (app.sel.mask >= 0 && app.sel.mask < int(sel->masks.size()))
          for (const Vec2 &pt : sel->masks[size_t(app.sel.mask)].points)
            if (dist(mouse, toScreen(pt)) < kPick) onCurrentPoint = true;
        const bool drawing = maskAddPoints && app.sel.mask >= 0 && app.sel.mask < int(sel->masks.size());
        if (!onCurrentPoint && !drawing) {
          auto hit = [&](Layer &l) {
            for (int mi = int(l.masks.size()) - 1; mi >= 0; --mi) {
              const Mask &mk = l.masks[size_t(mi)];
              if (mk.points.size() >= 3 && pointInPolygon(mc, maskOutline(mk))) return mi;
            }
            return -1;
          };
          int mi = hit(*sel);
          Layer *owner = mi >= 0 ? sel : nullptr;
          if (!owner)
            for (auto it = p.layers.rbegin(); it != p.layers.rend() && !owner; ++it)
              if (&*it != sel && it->visible && it->canvasId == viewCanvas && (mi = hit(*it)) >= 0) owner = &*it;
          if (owner && (owner != sel || mi != app.sel.mask)) {
            app.sel.layerId = owner->id;
            app.sel.mask = mi;
            app.sel.maskPoint = -1;
            app.sel.inspector = Inspector::Layer;
            break; // selected; dragging it starts with the next click
          }
        }
      }
      if (app.sel.mask < 0 || app.sel.mask >= int(sel->masks.size())) {
        if (clicked && maskAddPoints) { // first click creates a mask
          Mask m;
          m.name = T("Máscara ") + std::to_string(sel->masks.size() + 1);
          sel->masks.push_back(m);
          app.sel.mask = int(sel->masks.size()) - 1;
        } else {
          break;
        }
      }
      Mask &m = sel->masks[size_t(app.sel.mask)];
      if (editMask(m, app.sel.maskPoint, toScreen, mc, scale, dl, pal::u32(pal::kMagenta), 20)) app.edited();
      break;
    }
    }
    // Magnet guides: a thin yellow line across the canvas where the edge snapped.
    const float cW = float(p.canvasWidth(viewCanvas)), cH = float(p.canvasHeight(viewCanvas));
    if (!std::isnan(guideX)) dl->AddLine(toScreen({guideX, 0}), toScreen({guideX, cH}), pal::u32(pal::kYellow, 200), 1);
    if (!std::isnan(guideY)) dl->AddLine(toScreen({0, guideY}), toScreen({cW, guideY}), pal::u32(pal::kYellow, 200), 1);
  } else if (clicked) {
    int si = 0;
    if (Layer *hit = pickLayer(mc, si)) {
      app.sel.layerId = hit->id;
      app.sel.slice = si;
      app.sel.inspector = Inspector::Layer;
    }
  }

  // Cursor position readout.
  if (hovered) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.0f, %.0f", mc.x, mc.y);
    ImVec2 br = ImGui::GetItemRectMax();
    dl->AddText({br.x - 90, br.y - 20}, IM_COL32(180, 180, 180, 200), buf);
  }
}

bool Workspace::drawLedOverlay(App &app, ImDrawList *dl, ImVec2 origin, float scale) {
  if (!showLed) {
    if (tool == Tool::Led) tool = Tool::Select;
    return false;
  }
  Project &p = app.engine.project;
  ImGuiIO &io = ImGui::GetIO();
  auto toScreen = [&](Vec2 v) { return ImVec2{origin.x + v.x * scale, origin.y + v.y * scale}; };
  Vec2 mc{(io.MousePos.x - origin.x) / scale, (io.MousePos.y - origin.y) / scale};
  bool ledTool = tool == Tool::Led;

  for (auto &m : p.ledMappings) {
    if (m.canvasId != viewCanvas) continue;
    bool selected = ledTool && m.id == app.sel.ledId;
    ImU32 col = !m.enabled ? IM_COL32(120, 120, 120, 120)
                           : selected ? IM_COL32(60, 230, 255, 255) : IM_COL32(60, 230, 255, ledTool ? 170 : 90);
    ImVec2 q[4];
    for (int i = 0; i < 4; ++i) q[i] = toScreen(m.area.corners[size_t(i)]);
    dl->AddPolyline(q, 4, col, ImDrawFlags_Closed, selected ? 2.0f : 1.0f);
    // One dot per LED, coloured with what is being sent.
    int cols = std::max(1, m.cols), rows = std::max(1, m.rows);
    const std::vector<float> *rgb = app.engine.leds.colours(m.id);
    if (cols * rows <= 4096) {
      Mat3 h = Mat3::squareToQuad(m.area.corners);
      float r = std::clamp(std::min(scale * 6.0f, 4.0f), 1.5f, 4.0f);
      for (int y = 0; y < rows; ++y)
        for (int x = 0; x < cols; ++x) {
          ImVec2 c = toScreen(h.apply({(float(x) + 0.5f) / float(cols), (float(y) + 0.5f) / float(rows)}));
          size_t i = size_t(y * cols + x) * 3;
          ImU32 fill = rgb && i + 2 < rgb->size()
                           ? IM_COL32(int((*rgb)[i] * 255), int((*rgb)[i + 1] * 255), int((*rgb)[i + 2] * 255), 255)
                           : IM_COL32(40, 40, 40, 255);
          dl->AddCircleFilled(c, r, fill);
          if (selected) dl->AddCircle(c, r, IM_COL32(0, 0, 0, 160));
        }
    }
    if (ledTool || selected)
      dl->AddText({q[0].x, q[0].y - 16}, col, m.name.c_str());
  }
  if (!ledTool) return false;

  bool hovered = ImGui::IsItemHovered();
  bool clicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !io.KeyAlt;
  LedMapping *sel = p.ledMapping(app.sel.ledId);
  if (sel && !sel->locked)
    for (int c = 0; c < 4; ++c) handle(dl, toScreen(sel->area.corners[size_t(c)]), IM_COL32(60, 230, 255, 255), app.sel.corner == c);

  if (clicked) {
    int best = -1;
    float bestD = kPick;
    if (sel && !sel->locked)
      for (int c = 0; c < 4; ++c) {
        float d = dist(io.MousePos, toScreen(sel->area.corners[size_t(c)]));
        if (d < bestD) { bestD = d; best = c; }
      }
    if (best >= 0) {
      app.sel.corner = best;
      grab_ = sel->area.corners[size_t(best)] - mc;
      dragging_ = true;
      dragKind_ = 8;
    } else {
      // Pick the top-most mapping under the cursor (last drawn wins).
      LedMapping *hit = nullptr;
      for (auto &m : p.ledMappings) {
        if (m.canvasId != viewCanvas) continue;
        std::vector<Vec2> poly(m.area.corners.begin(), m.area.corners.end());
        if (pointInPolygon(mc, poly)) hit = &m;
      }
      if (hit) {
        app.sel.ledId = hit->id;
        app.sel.inspector = Inspector::Led;
        if (!hit->locked) { dragging_ = true; dragKind_ = 9; }
      }
    }
  }
  sel = p.ledMapping(app.sel.ledId);
  if (sel && !sel->locked && dragging_) {
    if (dragKind_ == 8 && app.sel.corner >= 0) {
      sel->area.corners[size_t(app.sel.corner)] = mc + grab_;
      app.edited();
    } else if (dragKind_ == 9 && (io.MouseDelta.x != 0 || io.MouseDelta.y != 0)) {
      sel->area.translate({io.MouseDelta.x / scale, io.MouseDelta.y / scale});
      app.edited();
    }
  }
  if (p.ledMappings.empty())
    dl->AddText({origin.x + 8, origin.y + 8}, IM_COL32(255, 255, 255, 220),
                T("Crie uma fita em Propriedades > LED"));
  return true;
}

void Workspace::drawOutputOverlay(App &app, ImDrawList *dl, ImVec2 origin, ImVec2 size) {
  OutputConfig *o = app.engine.project.output(viewOutputId);
  if (!o) return;
  ImGuiIO &io = ImGui::GetIO();
  auto toScreen = [&](Vec2 v) { return ImVec2{origin.x + v.x * size.x, origin.y + v.y * size.y}; };
  Vec2 mn{(io.MousePos.x - origin.x) / size.x, (io.MousePos.y - origin.y) / size.y};
  bool clicked = ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !io.KeyAlt && tool != Tool::Hand;
  if (dragging_ && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) dragging_ = false;
  Warp &w = o->warp;
  // Magnet in projector space (0..1): the edges, the centre and the other points;
  // the guides are drawn across the output.
  auto outputSnap = [&](Vec2 pt, const std::vector<float> &xs, const std::vector<float> &ys) {
    if (snap == io.KeyCtrl) return pt;
    float gx = NAN, gy = NAN, dx = 0, dy = 0;
    gx = snapAxis({pt.x}, xs, kSnapPx / std::max(1.0f, size.x), dx);
    gy = snapAxis({pt.y}, ys, kSnapPx / std::max(1.0f, size.y), dy);
    if (!std::isnan(gx)) dl->AddLine(toScreen({gx, 0}), toScreen({gx, 1}), pal::u32(pal::kYellow, 200), 1);
    if (!std::isnan(gy)) dl->AddLine(toScreen({0, gy}), toScreen({1, gy}), pal::u32(pal::kYellow, 200), 1);
    return Vec2{pt.x + dx, pt.y + dy};
  };

  auto pts = warpOutline(w);
  std::vector<ImVec2> sp;
  for (auto &v : pts) sp.push_back(toScreen(v));
  dl->AddPolyline(sp.data(), int(sp.size()), pal::u32(pal::kCyan), ImDrawFlags_Closed, 2);

  // Output masks (projector space, 0..1).
  for (size_t mi = 0; mi < o->masks.size(); ++mi) {
    const Mask &m = o->masks[mi];
    if (m.points.empty()) continue;
    std::vector<ImVec2> sp;
    for (auto &v : maskOutline(m)) sp.push_back(toScreen(v));
    bool active = int(mi) == app.sel.outMask && tool == Tool::Mask;
    ImU32 col = pal::u32(m.subtract ? pal::Rgb{200, 50, 150} : pal::kMagenta, active ? 255 : 130);
    dl->AddPolyline(sp.data(), int(sp.size()), col, ImDrawFlags_Closed, active ? 2.0f : 1.0f);
  }

  if (tool == Tool::Mask) {
    // A click on another output mask selects it (topmost first).
    if (clicked && !io.KeyAlt && !(maskAddPoints && app.sel.outMask >= 0 && app.sel.outMask < int(o->masks.size()))) {
      bool onCurrentPoint = false;
      if (app.sel.outMask >= 0 && app.sel.outMask < int(o->masks.size()))
        for (const Vec2 &pt : o->masks[size_t(app.sel.outMask)].points)
          if (dist(io.MousePos, toScreen(pt)) < kPick) onCurrentPoint = true;
      if (!onCurrentPoint)
        for (int mi = int(o->masks.size()) - 1; mi >= 0; --mi) {
          const Mask &mk = o->masks[size_t(mi)];
          if (mk.points.size() >= 3 && pointInPolygon(mn, maskOutline(mk))) {
            if (mi != app.sel.outMask) {
              app.sel.outMask = mi;
              app.sel.outMaskPoint = -1;
              return;
            }
            break;
          }
        }
    }
    if (app.sel.outMask < 0 || app.sel.outMask >= int(o->masks.size())) {
      if (!clicked || !maskAddPoints) return;
      Mask m;
      m.name = T("Máscara ") + std::to_string(o->masks.size() + 1);
      m.subtract = true;
      m.feather = 20;
      o->masks.push_back(m);
      app.sel.outMask = int(o->masks.size()) - 1;
    }
    Mask &m = o->masks[size_t(app.sel.outMask)];
    if (editMask(m, app.sel.outMaskPoint, toScreen, mn, std::max(1.0f, size.x), dl, pal::u32(pal::kMagenta), 30))
      app.edited();
    dl->AddText({origin.x + 8, origin.y + 8}, IM_COL32(255, 255, 255, 220),
                maskAddPoints ? T("Máscara da saída: clique adiciona ponto, arraste move (Shift: linha reta), botão direito: arredondar / reto, Alt+clique faz curva, arraste dentro move a máscara (com Adicionar pontos ligado: Ctrl+arraste).")
                              : T("Máscara da saída: arraste os pontos; ligue \"Adicionar pontos\" para criar novos."));
    return;
  }

  // Perspective and mesh together (as in Resolume): the rings on the corners
  // move the perspective, the squares move the mesh points (a square on a
  // corner sits inside its ring; the square wins at its centre).
  const float ringR = 16, squareR = 6;
  const int count = int(w.mesh.size());
  syncMeshSel(app, meshOwnerNow(app), count);
  auto pointAt = [&](int i) { return w.meshPointDest(i % w.meshCols, i / w.meshCols); }; // output units
  drawMeshGrid(dl, w, toScreen, pal::u32(pal::kCyan, w.hasMesh() ? 170 : 90));
  int hoverPoint = -1, hoverCorner = -1;
  if (ImGui::IsItemHovered() && !dragging_) {
    // 16 px of reach; a point sitting on a perspective corner keeps a tight
    // one, so the ring around it can still be grabbed.
    float best = 16;
    for (int r = 0; r < w.meshRows; ++r)
      for (int c = 0; c < w.meshCols; ++c) {
        const ImVec2 q = toScreen(w.meshPointDest(c, r));
        bool onCorner = false;
        for (int k = 0; k < 4; ++k)
          if (dist(q, toScreen(w.corners[size_t(k)])) < ringR * 0.5f) onCorner = true;
        if (float d = dist(io.MousePos, q); d < best && (!onCorner || d < squareR + 3)) { best = d; hoverPoint = r * w.meshCols + c; }
      }
    if (hoverPoint < 0) {
      float bestC = ringR + 6;
      for (int c = 0; c < 4; ++c)
        if (float d = dist(io.MousePos, toScreen(w.corners[size_t(c)])); d < bestC) { bestC = d; hoverCorner = c; }
    }
  }
  for (int c = 0; c < 4; ++c) {
    bool hot = c == hoverCorner || (dragging_ && dragKind_ == 6 && app.sel.corner == c);
    ImVec2 q = toScreen(w.corners[size_t(c)]);
    dl->AddCircleFilled(q, ringR, pal::u32(pal::kCyan, hot ? 90 : 30));
    dl->AddCircle(q, ringR, hot ? IM_COL32(255, 255, 255, 255) : pal::u32(pal::kCyan), 0, hot ? 3.0f : 2.0f);
  }
  for (int r = 0; r < w.meshRows; ++r)
    for (int c = 0; c < w.meshCols; ++c) {
      int i = r * w.meshCols + c;
      bool hot = i == hoverPoint || meshSelected(app, i);
      ImVec2 q = toScreen(w.meshPointDest(c, r));
      float hr = hot ? squareR + 1 : squareR - 1;
      dl->AddRectFilled({q.x - hr, q.y - hr}, {q.x + hr, q.y + hr}, hot ? IM_COL32(255, 255, 255, 255) : IM_COL32(20, 20, 20, 230));
      dl->AddRect({q.x - hr, q.y - hr}, {q.x + hr, q.y + hr}, pal::u32(pal::kCyan), 0, 0, 1.5f);
    }
  if (hoverPoint >= 0 || hoverCorner >= 0) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
  if (hoverCorner >= 0) ImGui::SetItemTooltip("%s", T("Bola: perspectiva (cantos)"));
  else if (hoverPoint >= 0) ImGui::SetItemTooltip("%s", T("Quadrado: ponto da malha (duplo clique na imagem adiciona linha e coluna)"));
  if (clicked) {
    if (hoverCorner >= 0 && hoverPoint < 0) {
      app.sel.corner = hoverCorner;
      app.sel.meshPoint = -1;
      meshSel_.clear();
      grab_ = w.corners[size_t(hoverCorner)] - mn;
      dragging_ = true;
      dragKind_ = 6;
    } else {
      app.sel.corner = -1;
      switch (meshClick(app, hoverPoint)) {
      case 1:
        grab_ = pointAt(app.sel.meshPoint) - mn;
        dragging_ = true;
        dragKind_ = 7;
        break;
      case 2:
        meshDragFrom_.clear();
        for (int i : meshSel_) meshDragFrom_.push_back(pointAt(i));
        meshDragMouse_ = mn;
        dragging_ = true;
        dragKind_ = 14;
        break;
      case 3: dragging_ = true; dragKind_ = 13; break;
      default: break;
      }
    }
  }
  meshBox(app, dl, count, [&](int i) { return toScreen(pointAt(i)); });
  if (dragging_ && dragKind_ == 14 && meshDragFrom_.size() == meshSel_.size()) {
    const Vec2 d = mn - meshDragMouse_;
    for (size_t k = 0; k < meshSel_.size(); ++k) w.mesh[size_t(meshSel_[k])] = w.unmapPerspective(meshDragFrom_[k] + d);
    app.edited();
  }
  if (dragging_ && dragKind_ == 7 && app.sel.meshPoint >= 0 && app.sel.meshPoint < int(w.mesh.size())) {
    std::vector<float> xs = {0, 0.5f, 1}, ys = {0, 0.5f, 1};
    const int pr = app.sel.meshPoint / w.meshCols, pc = app.sel.meshPoint % w.meshCols;
    for (int r = 0; r < w.meshRows; ++r)
      for (int c = 0; c < w.meshCols; ++c)
        if ((r == pr) != (c == pc)) {
          Vec2 q = w.meshPointDest(c, r);
          xs.push_back(q.x);
          ys.push_back(q.y);
        }
    w.mesh[size_t(app.sel.meshPoint)] = w.unmapPerspective(outputSnap(mn + grab_, xs, ys));
    app.edited();
  }
  if (dragging_ && dragKind_ == 6 && app.sel.corner >= 0) {
    std::vector<float> xs = {0, 0.5f, 1}, ys = {0, 0.5f, 1};
    for (int c = 0; c < 4; ++c)
      if (c != app.sel.corner) {
        xs.push_back(w.corners[size_t(c)].x);
        ys.push_back(w.corners[size_t(c)].y);
      }
    w.corners[size_t(app.sel.corner)] = outputSnap(mn + grab_, xs, ys);
    app.edited();
  }
  // Not with the Hand (or Alt, which pans): it promises not to edit anything.
  if (tool != Tool::Hand && !ImGui::GetIO().KeyAlt && ImGui::IsItemHovered() &&
      ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
    Vec2 uv;
    if (w.unmap(mn, uv) && w.insertLines(uv.x, uv.y)) {
      dragging_ = false;
      meshBand_ = false;
      app.sel.meshPoint = -1;
      app.edited();
    }
  }
  dl->AddText({origin.x + 8, origin.y + 8}, IM_COL32(255, 255, 255, 220),
              meshSel_.size() > 1
                  ? (std::to_string(meshSel_.size()) + T(" pontos selecionados: arraste um deles ou use as setas para mover todos")).c_str()
                  : T("Bola: perspectiva · quadrado: malha · duplo clique adiciona linha e coluna · Shift/Ctrl+clique ou área: vários pontos"));
}

// ---------------------------------------------------------------- several mesh points

void Workspace::syncMeshSel(App &app, const std::string &owner, int count) {
  if (owner != meshSelOwner_ || count != meshSelCount_) {
    meshSel_.clear();
    meshBand_ = false;
    meshSelOwner_ = owner;
    meshSelCount_ = count;
  }
  meshSel_.erase(std::remove_if(meshSel_.begin(), meshSel_.end(), [&](int i) { return i < 0 || i >= count; }), meshSel_.end());
  if (app.sel.meshPoint >= count) app.sel.meshPoint = -1;
}

bool Workspace::meshSelected(const App &app, int i) const {
  return i == app.sel.meshPoint || std::find(meshSel_.begin(), meshSel_.end(), i) != meshSel_.end();
}

int Workspace::meshClick(App &app, int hit) {
  ImGuiIO &io = ImGui::GetIO();
  const bool add = io.KeyShift || io.KeyCtrl;
  if (hit < 0) {
    meshBand_ = true;
    meshBandAdd_ = add;
    meshBandFrom_ = io.MousePos;
    return 3;
  }
  // The last point clicked alone may not be in the list yet (Tab, older selection).
  if (meshSel_.empty() && app.sel.meshPoint >= 0 && app.sel.meshPoint != hit && add) meshSel_.push_back(app.sel.meshPoint);
  auto it = std::find(meshSel_.begin(), meshSel_.end(), hit);
  if (add) {
    if (it != meshSel_.end()) { // Shift/Ctrl on a selected point: out of the selection
      meshSel_.erase(it);
      app.sel.meshPoint = meshSel_.empty() ? -1 : meshSel_.back();
      return 0;
    }
    meshSel_.push_back(hit);
  } else if (it == meshSel_.end()) {
    meshSel_.assign(1, hit); // a plain click on another point: only that one
  }
  app.sel.meshPoint = hit;
  return meshSel_.size() > 1 ? 2 : 1;
}

void Workspace::meshBox(App &app, ImDrawList *dl, int count, const std::function<ImVec2(int)> &screenOf) {
  if (!meshBand_) return;
  const ImVec2 a = meshBandFrom_, b = ImGui::GetIO().MousePos;
  const ImVec2 lo{std::min(a.x, b.x), std::min(a.y, b.y)}, hi{std::max(a.x, b.x), std::max(a.y, b.y)};
  dl->AddRectFilled(lo, hi, pal::u32(pal::kCyan, 35));
  dl->AddRect(lo, hi, pal::u32(pal::kCyan), 0, 0, 1.0f);
  if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) return;
  meshBand_ = false;
  if (!meshBandAdd_) {
    meshSel_.clear();
    app.sel.meshPoint = -1;
  }
  if (hi.x - lo.x < 3 && hi.y - lo.y < 3) return; // a click on empty space: nothing selected
  for (int i = 0; i < count; ++i) {
    ImVec2 q = screenOf(i);
    if (q.x >= lo.x && q.x <= hi.x && q.y >= lo.y && q.y <= hi.y &&
        std::find(meshSel_.begin(), meshSel_.end(), i) == meshSel_.end())
      meshSel_.push_back(i);
  }
  app.sel.meshPoint = meshSel_.empty() ? -1 : meshSel_.back();
}

std::string Workspace::meshOwnerNow(const App &app) const {
  if (viewOutputId >= 0) return "O" + std::to_string(viewOutputId);
  return "L" + std::to_string(app.sel.layerId) + "/" + std::to_string(app.sel.slice);
}

void Workspace::handleShortcuts(App &app) {
  ImGuiIO &io = ImGui::GetIO();
  // Mesh: Ctrl+A takes every point of the mesh being edited, Esc none.
  if (tool == Tool::Mesh && keysActive && !io.WantTextInput) {
    Project &p = app.engine.project;
    const Warp *mw = nullptr;
    if (const OutputConfig *o = viewOutputId >= 0 ? p.output(viewOutputId) : nullptr) mw = &o->warp;
    else if (const Layer *l = p.layer(app.sel.layerId); l && !l->slices.empty())
      mw = &l->slices[size_t(std::clamp(app.sel.slice, 0, int(l->slices.size()) - 1))].warp;
    if (mw && io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_A, false)) {
      syncMeshSel(app, meshOwnerNow(app), int(mw->mesh.size()));
      meshSel_.clear();
      for (int i = 0; i < int(mw->mesh.size()); ++i) meshSel_.push_back(i);
      app.sel.meshPoint = meshSel_.empty() ? -1 : meshSel_.back();
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
      meshSel_.clear();
      app.sel.meshPoint = -1;
    }
  }
  if (io.WantTextInput || io.KeyCtrl) return;
  if (ImGui::IsKeyPressed(ImGuiKey_V, false)) tool = Tool::Select;
  if (ImGui::IsKeyPressed(ImGuiKey_E, false)) tool = Tool::Scale;
  if (ImGui::IsKeyPressed(ImGuiKey_M, false)) tool = Tool::Perspective;
  if (ImGui::IsKeyPressed(ImGuiKey_G, false)) tool = Tool::Mesh;
  if (ImGui::IsKeyPressed(ImGuiKey_K, false)) tool = Tool::Mask;
  if (ImGui::IsKeyPressed(ImGuiKey_H, false)) tool = Tool::Hand;
  if (showLed && ImGui::IsKeyPressed(ImGuiKey_L, false)) tool = Tool::Led;
  if (ImGui::IsKeyPressed(ImGuiKey_F, false)) fitRequested = true;
  if (!keysActive) return;

  Project &p = app.engine.project;
  OutputConfig *o = viewOutputId >= 0 ? p.output(viewOutputId) : nullptr;
  Layer *l = p.layer(app.sel.layerId);

  if (ImGui::IsKeyPressed(ImGuiKey_Tab)) {
    if (tool == Tool::Perspective || tool == Tool::Led) app.sel.corner = (std::max(app.sel.corner, -1) + 1) % 4;
    if (tool == Tool::Mesh) {
      int n = 0;
      if (o) n = int(o->warp.mesh.size());
      else if (l) n = int(l->slices[size_t(std::clamp(app.sel.slice, 0, int(l->slices.size()) - 1))].warp.mesh.size());
      if (n) app.sel.meshPoint = (std::max(app.sel.meshPoint, -1) + 1) % n;
      meshSel_.clear(); // Tab walks one point at a time
    }
    if (tool == Tool::Mask && l && app.sel.mask >= 0 && app.sel.mask < int(l->masks.size())) {
      int n = int(l->masks[size_t(app.sel.mask)].points.size());
      if (n) app.sel.maskPoint = (std::max(app.sel.maskPoint, -1) + 1) % n;
    }
  }

  // Arrow keys nudge the selected handle.
  Vec2 d;
  float step = io.KeyShift ? 10.0f : 1.0f;
  if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) d.x -= step;
  if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) d.x += step;
  if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) d.y -= step;
  if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) d.y += step;
  bool del = ImGui::IsKeyPressed(ImGuiKey_Delete) || ImGui::IsKeyPressed(ImGuiKey_Backspace);
  if (d.x == 0 && d.y == 0 && !del) return;

  if (tool == Tool::Led) {
    LedMapping *m = p.ledMapping(app.sel.ledId);
    if (!m || m->locked || (d.x == 0 && d.y == 0)) return;
    if (app.sel.corner >= 0) m->area.corners[size_t(app.sel.corner)] += d;
    else m->area.translate(d);
    app.edited();
    return;
  }

  if (o) {
    Vec2 nd{d.x * 0.001f, d.y * 0.001f};
    if (tool == Tool::Perspective && app.sel.corner >= 0) o->warp.corners[size_t(app.sel.corner)] += nd;
    else if (tool == Tool::Mesh && (!meshSel_.empty() || app.sel.meshPoint >= 0)) {
      std::vector<int> pts = meshSel_.empty() ? std::vector<int>{app.sel.meshPoint} : meshSel_;
      for (int i : pts)
        if (i >= 0 && i < int(o->warp.mesh.size())) o->warp.mesh[size_t(i)] += nd;
    } else return;
    app.edited();
    return;
  }
  if (!l) return;
  Slice &s = l->slices[size_t(std::clamp(app.sel.slice, 0, int(l->slices.size()) - 1))];
  switch (tool) {
  case Tool::Hand: return;
  case Tool::Led: break;
  case Tool::Select:
  case Tool::Scale: keepInPlace(*l, [&] { s.warp.translate(layerDelta(*l, d)); }); break;
  case Tool::Perspective:
    if (app.sel.corner < 0) return;
    keepInPlace(*l, [&] { s.warp.corners[size_t(app.sel.corner)] += layerDelta(*l, d); });
    break;
  case Tool::Mesh: {
    // Every selected point (or the last one clicked), nudged in canvas pixels
    // and converted back to the mesh's unit space.
    std::vector<int> pts = meshSel_.empty() ? std::vector<int>{app.sel.meshPoint} : meshSel_;
    bool moved = false;
    for (int i : pts) {
      if (i < 0 || i >= int(s.warp.mesh.size())) continue;
      Vec2 cur = s.warp.meshPointDest(i % s.warp.meshCols, i / s.warp.meshCols);
      s.warp.mesh[size_t(i)] = s.warp.unmapPerspective(cur + d);
      moved = true;
    }
    if (!moved) return;
    break;
  }
  case Tool::Mask: {
    if (app.sel.mask < 0 || app.sel.mask >= int(l->masks.size())) return;
    Mask &m = l->masks[size_t(app.sel.mask)];
    if (app.sel.maskPoint < 0 || app.sel.maskPoint >= int(m.points.size())) return;
    if (del) { // the curve handles go with their point, or the next points get them
      m.ensureTangents();
      m.points.erase(m.points.begin() + app.sel.maskPoint);
      m.tanIn.erase(m.tanIn.begin() + app.sel.maskPoint);
      m.tanOut.erase(m.tanOut.begin() + app.sel.maskPoint);
      app.sel.maskPoint = -1;
    } else {
      m.points[size_t(app.sel.maskPoint)] += d;
    }
    break;
  }
  }
  app.edited();
}

} // namespace lumen
