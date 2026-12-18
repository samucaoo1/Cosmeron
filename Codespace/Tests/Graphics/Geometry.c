#include "../../Cosmeron/Modules/Graphics/Graphics.h"

#include <assert.h>
#include <stdio.h>

static bool NearF(float a, float b, float eps) {
  float d = a - b;
  if (d < 0.0f) {
    d = -d;
  }
  return d <= eps;
}

static void TestGeometryPrimitives(void) {
  MODULE_TYPED(Tuple, Dual, Float32) p0 = {.x = 0.0f, .y = 0.0f};
  MODULE_TYPED(Tuple, Dual, Float32) p1 = {.x = 3.0f, .y = 4.0f};
  assert(NearF(MODULE_CALL(Graphics, Geometry, DistanceSquared, (p0, p1)),
               25.0f, 1e-4f));
  assert(NearF(MODULE_CALL(Graphics, Geometry, Distance, (p0, p1)), 5.0f,
               1e-4f));

  MODULE_TYPE(Graphics, Rect2D) r1 = {
      .origin = {.x = 1.0f, .y = 2.0f}, .size = {.x = 4.0f, .y = 5.0f}};
  MODULE_TYPE(Graphics, Rect2D) r2 = {
      .origin = {.x = 3.0f, .y = 4.0f}, .size = {.x = 4.0f, .y = 5.0f}};
  MODULE_TYPE(Graphics, Rect2D) inter = {0};

  assert(MODULE_CALL(Graphics, Geometry, PointInRect,
                     ((MODULE_TYPED(Tuple, Dual, Float32)){.x = 2.0f, .y = 3.0f},
                      &r1)));
  assert(!MODULE_CALL(
      Graphics, Geometry, PointInRect,
      ((MODULE_TYPED(Tuple, Dual, Float32)){.x = 6.0f, .y = 3.0f}, &r1)));
  assert(MODULE_CALL(Graphics, Geometry, RectIntersectsRect, (&r1, &r2)));
  assert(MODULE_CALL(Graphics, Geometry, RectIntersection, (&r1, &r2, &inter)));
  assert(NearF(inter.origin.x, 3.0f, 1e-4f));
  assert(NearF(inter.origin.y, 4.0f, 1e-4f));
  assert(NearF(inter.size.x, 2.0f, 1e-4f));
  assert(NearF(inter.size.y, 3.0f, 1e-4f));

  MODULE_TYPE(Graphics, Circle2D) c1 = {
      .center = {.x = 0.0f, .y = 0.0f}, .radius = 5.0f};
  MODULE_TYPE(Graphics, Circle2D) c2 = {
      .center = {.x = 8.0f, .y = 0.0f}, .radius = 4.0f};
  assert(MODULE_CALL(Graphics, Geometry, PointInCircle,
                     ((MODULE_TYPED(Tuple, Dual, Float32)){.x = 3.0f, .y = 4.0f},
                      &c1)));
  assert(MODULE_CALL(Graphics, Geometry, CircleIntersectsCircle, (&c1, &c2)));

  MODULE_TYPE(Graphics, Triangle2D) tri = {
      .a = {.x = 0.0f, .y = 0.0f},
      .b = {.x = 4.0f, .y = 0.0f},
      .c = {.x = 0.0f, .y = 3.0f},
  };
  assert(NearF(MODULE_CALL(Graphics, Geometry, TriangleArea, (&tri)), 6.0f,
               1e-4f));
  assert(MODULE_CALL(
      Graphics, Geometry, PointInTriangle,
      ((MODULE_TYPED(Tuple, Dual, Float32)){.x = 1.0f, .y = 1.0f}, &tri)));
  assert(!MODULE_CALL(
      Graphics, Geometry, PointInTriangle,
      ((MODULE_TYPED(Tuple, Dual, Float32)){.x = 3.0f, .y = 3.0f}, &tri)));

  MODULE_TYPED(Tuple, Dual, Float32) poly[4] = {
      {.x = 0.0f, .y = 0.0f},
      {.x = 4.0f, .y = 0.0f},
      {.x = 4.0f, .y = 4.0f},
      {.x = 0.0f, .y = 4.0f},
  };
  assert(NearF(MODULE_CALL(Graphics, Geometry, PolygonArea, (poly, 4U)), 16.0f,
               1e-4f));
  assert(MODULE_CALL(
      Graphics, Geometry, PointInPolygon,
      ((MODULE_TYPED(Tuple, Dual, Float32)){.x = 2.0f, .y = 2.0f}, poly, 4U)));

  MODULE_TYPED(Tuple, Dual, Float32) centroid = {0};
  assert(MODULE_CALL(Graphics, Geometry, PolygonCentroid,
                     (poly, 4U, &centroid)) == STATUS_CONST(SUCCESS));
  assert(NearF(centroid.x, 2.0f, 1e-4f) && NearF(centroid.y, 2.0f, 1e-4f));

  MODULE_TYPE(Graphics, Bounds2D) box = {0};
  assert(MODULE_CALL(Graphics, Geometry, BoundingBox, (poly, 4U, &box)) ==
         STATUS_CONST(SUCCESS));
  assert(NearF(box.min.x, 0.0f, 1e-4f) && NearF(box.max.x, 4.0f, 1e-4f));

  MODULE_TYPE(Graphics, Line2D) l1 = {
      .start = {.x = 0.0f, .y = 0.0f}, .end = {.x = 4.0f, .y = 4.0f}};
  MODULE_TYPE(Graphics, Line2D) l2 = {
      .start = {.x = 0.0f, .y = 4.0f}, .end = {.x = 4.0f, .y = 0.0f}};
  MODULE_TYPED(Tuple, Dual, Float32) hitPt = {0};
  assert(MODULE_CALL(Graphics, Geometry, LineIntersectsLine,
                     (&l1, &l2, &hitPt)));
  assert(NearF(hitPt.x, 2.0f, 1e-4f) && NearF(hitPt.y, 2.0f, 1e-4f));

  MODULE_TYPE(Graphics, Ray2D) ray = {
      .origin = {.x = -10.0f, .y = 0.0f},
      .direction = {.x = 1.0f, .y = 0.0f},
  };
  MODULE_TYPE(Graphics, Hit2D) hit = {0};
  assert(MODULE_CALL(Graphics, Geometry, RayIntersectsCircle,
                     (&ray, &c1, &hit)));
  assert(hit.hit && NearF(hit.distance, 5.0f, 1e-4f));
  assert(NearF(hit.point.x, -5.0f, 1e-4f));

  MODULE_TYPE(Graphics, Ray2D) rectRay = {
      .origin = {.x = -2.0f, .y = 3.0f},
      .direction = {.x = 1.0f, .y = 0.0f},
  };
  assert(MODULE_CALL(Graphics, Geometry, RayIntersectsRect,
                     (&rectRay, &r1, &hit)));
  assert(hit.hit && NearF(hit.distance, 3.0f, 1e-4f));
  assert(NearF(hit.normal.x, -1.0f, 1e-4f));
}

static void TestTransform2D(void) {
  const float halfPi = 1.5707963267948966f;
  MODULE_TYPE(Graphics, Transform2D) t =
      MODULE_CALL(Graphics, Transform, Identity, ());
  assert(NearF(MODULE_CALL(Graphics, Transform, Determinant, (&t)), 1.0f,
               1e-5f));

  assert(MODULE_CALL(Graphics, Transform, Translate, (&t, 10.0f, 5.0f)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Transform, Rotate, (&t, halfPi)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Transform, Scale, (&t, 2.0f, 2.0f)) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPED(Tuple, Dual, Float32) pt = {.x = 1.0f, .y = 0.0f};
  MODULE_TYPED(Tuple, Dual, Float32) outPt = {0};
  assert(MODULE_CALL(Graphics, Transform, ApplyPoint, (&t, pt, &outPt)) ==
         STATUS_CONST(SUCCESS));
  assert(NearF(outPt.x, 10.0f, 1e-3f));
  assert(NearF(outPt.y, 7.0f, 1e-3f));

  MODULE_TYPE(Graphics, Transform2D) inv = {0};
  assert(MODULE_CALL(Graphics, Transform, Invert, (&t, &inv)) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPED(Tuple, Dual, Float32) roundTrip = {0};
  assert(MODULE_CALL(Graphics, Transform, ApplyPoint,
                     (&inv, outPt, &roundTrip)) == STATUS_CONST(SUCCESS));
  assert(NearF(roundTrip.x, 1.0f, 1e-3f));
  assert(NearF(roundTrip.y, 0.0f, 1e-3f));

  MODULE_TYPE(Graphics, Rect2D) rect = {
      .origin = {.x = 0.0f, .y = 0.0f}, .size = {.x = 2.0f, .y = 1.0f}};
  MODULE_TYPE(Graphics, Rect2D) bounds = {0};
  MODULE_TYPE(Graphics, Transform2D) rot =
      MODULE_CALL(Graphics, Transform, Identity, ());
  assert(MODULE_CALL(Graphics, Transform, Rotate, (&rot, halfPi)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Transform, ApplyRect, (&rot, &rect, &bounds)) ==
         STATUS_CONST(SUCCESS));
  assert(NearF(bounds.size.x, 1.0f, 1e-3f));
  assert(NearF(bounds.size.y, 2.0f, 1e-3f));
}

int main(void) {
  TestGeometryPrimitives();
  TestTransform2D();
  printf("Graphics/Geometry tests passed!\n");
  return 0;
}
