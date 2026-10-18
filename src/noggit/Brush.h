// This file is part of Noggit3, licensed under GNU General Public License (version 3).

#pragma once

struct BrushPaintSample
{
  float target = 0.f;
  float apply = 0.f;
  //! Falloff-opacity mode: only raise toward target, never lower existing alpha.
  bool additive = false;
};

class Brush
{
private:
  float _inner_radius = 0.f;
  float _outer_radius = 0.f;
  bool _falloff_opacity_enabled = false;
  float _falloff_opacity = 0.f;

  void updateFalloffBand();

public:
  void setInnerRadius(float inner);
  void setRadius(float outer);
  /// Legacy: inner = hardness * outer radius (hardness in [0, 1]).
  void setHardness(float hardness);
  void setFalloffOpacity(bool enabled, float opacity);
  float getInnerRadius() const;
  float getRadius() const;
  /// Legacy: inner / outer when outer > 0, else 0.
  float getHardness() const;
  float getValue(float dist) const;
  /// Inner radius 0: original linear falloff. Inner > 0: hard disk + optional falloff opacity.
  BrushPaintSample samplePaint(float dist, float inner_strength, float pressure) const;
  void init();
};
