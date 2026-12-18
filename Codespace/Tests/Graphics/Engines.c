#include "../../Cosmeron/Modules/Graphics/Graphics.h"

#include <assert.h>
#include <stdio.h>

static void TestSpriteTextAndPixel(void) {
  MODULE_TYPE(Graphics, Canvas) dstPx = {0};
  MODULE_TYPE(Graphics, Canvas) srcPx = {0};
  MODULE_TYPE(Graphics, Canvas) dstTx = {0};
  MODULE_TYPE(Graphics, Canvas) srcTx = {0};
  MODULE_TYPE(Text, Attribute, Cell) def =
      MODULE_FUNC(Text, Attribute, Default)();

  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&dstPx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 16U,
                                                          .y = 16U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&srcPx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 4U, .y = 4U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&dstPx, UINT32_C(0xFF000000))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&srcPx, UINT32_C(0xFFFF00FF))) == STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, SetPixel,
                     (&srcPx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 0U, .y = 0U},
                      UINT32_C(0xFF00FF00))) == STATUS_CONST(SUCCESS));

  MODULE_TYPE(Graphics, SpriteLayer) layer =
      MODULE_CALL(Graphics, Sprite, Layer, (&srcPx));
  layer.position = (MODULE_TYPED(Tuple, Dual, Int32)){.x = 4, .y = 4};
  layer.useColorKey = true;
  layer.colorKey = UINT32_C(0xFFFF00FF);
  layer.flipX = true;

  assert(MODULE_CALL(Graphics, Sprite, DrawWith, (&dstPx, &layer)) ==
         STATUS_CONST(SUCCESS));

  uint32_t c = 0U;
  /* (0,0) flipped horizontally lands at (4 + 3, 4 + 0) = (7, 4) */
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&dstPx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 7U, .y = 4U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF00FF00));
  /* Color-keyed pixels preserve dst black */
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&dstPx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 4U, .y = 4U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF000000));

  /* Animation FrameAt + DrawFrame */
  MODULE_TYPE(Graphics, SpriteFrame) frames[2] = {
      {.source = &srcPx,
       .region = {.left = 0U, .top = 0U, .right = 3U, .bottom = 3U},
       .duration = 10U},
      {.source = &srcPx,
       .region = {.left = 0U, .top = 0U, .right = 3U, .bottom = 3U},
       .duration = 20U},
  };
  MODULE_TYPE(Graphics, SpriteAnimation) anim = {
      .frames = frames, .count = 2U, .loop = true};
  size_t idx = 99U;
  assert(MODULE_CALL(Graphics, Sprite, FrameAt, (&anim, 35U, &idx)) ==
         STATUS_CONST(SUCCESS));
  assert(idx == 0U);
  assert(MODULE_CALL(Graphics, Sprite, DrawFrame,
                     (&dstPx, &anim, 15U, &layer)) == STATUS_CONST(SUCCESS));

  /* TEXT mode Sprite */
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&dstTx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 8U,
                                                          .row = 6U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&srcTx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 2U,
                                                          .row = 2U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Fill, (&srcTx, (uint32_t)'@', def)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Sprite, Draw,
                     (&dstTx, &srcTx,
                      (MODULE_TYPED(Tuple, Dual, Int32)){.x = 2, .y = 1})) ==
         STATUS_CONST(SUCCESS));
  uint32_t cp = 0U;
  MODULE_TYPE(Text, Attribute, Cell) attr = {0};
  assert(MODULE_CALL(Graphics, Canvas, Get,
                     (&dstTx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 3U, .row = 2U},
                      &cp, &attr)) == STATUS_CONST(SUCCESS));
  assert(cp == (uint32_t)'@');

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&srcTx)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&dstTx)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&srcPx)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&dstPx)) ==
         STATUS_CONST(SUCCESS));
}

static void TestRaycastingTextAndPixel(void) {
  static const uint16_t mapCells[16] = {
      1U, 1U, 1U, 1U,
      1U, 0U, 0U, 1U,
      1U, 0U, 0U, 1U,
      1U, 1U, 1U, 1U,
  };
  MODULE_TYPE(Graphics, RaycastCamera) cam = {
      .position = {.x = 1.5f, .y = 1.5f},
      .direction = {.x = 1.0f, .y = 0.0f},
      .plane = {.x = 0.0f, .y = 0.66f},
      .maxDistance = 16.0f,
      .wallHeight = 1.0f,
      .horizon = 0.5f,
  };
  MODULE_TYPE(Graphics, RaycastRay) ray = {0};
  MODULE_TYPE(Graphics, RaycastHit) hit = {0};
  MODULE_TYPE(Graphics, RaycastGridMap) map = {
      .cells = mapCells,
      .size = {.x = 4U, .y = 4U},
      .stride = 4U,
      .cellCount = 16U,
  };

  assert(MODULE_CALL(Graphics, Raycast, CameraRay, (&cam, 16U, 32U, &ray)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Raycast, GridCast, (&map, &ray, &hit)) ==
         STATUS_CONST(SUCCESS));
  assert(hit.material == 1U);
  assert(hit.distance > 1.0f && hit.distance < 2.0f);

  /* PIXEL scene + sprite occlusion */
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, Canvas) spriteTex = {0};
  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 32U,
                                                          .y = 24U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&spriteTex,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 4U, .y = 4U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&spriteTex, UINT32_C(0xFFFFFF00))) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Graphics, RaycastScene) pxScene = {
      .map = map,
      .wallBrush =
          MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFFFF0000))),
      .sideBrush =
          MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFFAA0000))),
      .ceilingBrush =
          MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFF112233))),
      .floorBrush =
          MODULE_CALL(Graphics, Raster, BrushColor, (UINT32_C(0xFF332211))),
  };
  float depth[32] = {0};
  assert(MODULE_CALL(Graphics, Raycast, RenderColumnsDepth,
                     (&px, &pxScene, &cam, depth, 32U)) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Graphics, RaycastSprite) rSprite = {
      .image = MODULE_CALL(Graphics, Sprite, Layer, (&spriteTex)),
      .position = {.x = 2.5f, .y = 1.5f},
      .size = {.x = 0.5f, .y = 0.5f},
      .elevation = -0.25f,
  };
  assert(MODULE_CALL(Graphics, Raycast, RenderSprites,
                     (&px, &cam, &rSprite, 1U, depth, 32U)) ==
         STATUS_CONST(SUCCESS));

  uint32_t c = 0U;
  /* Top row is ceiling, center has sprite yellow */
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 16U, .y = 0U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF112233));
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 16U, .y = 12U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFFFFFF00));

  /* TEXT scene */
  MODULE_TYPE(Graphics, Canvas) tx = {0};
  MODULE_TYPE(Text, Attribute, Cell) def =
      MODULE_FUNC(Text, Attribute, Default)();
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&tx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 32U,
                                                          .row = 16U})) ==
         STATUS_CONST(SUCCESS));
  MODULE_TYPE(Graphics, RaycastScene) txScene = {
      .map = map,
      .wallBrush = MODULE_CALL(Graphics, Raster, BrushCell,
                               ((uint32_t)'#', def)),
      .sideBrush = MODULE_CALL(Graphics, Raster, BrushCell,
                               ((uint32_t)'|', def)),
      .ceilingBrush = MODULE_CALL(Graphics, Raster, BrushCell,
                                  ((uint32_t)' ', def)),
      .floorBrush = MODULE_CALL(Graphics, Raster, BrushCell,
                                ((uint32_t)'.', def)),
  };
  assert(MODULE_CALL(Graphics, Raycast, RenderColumns,
                     (&tx, &txScene, &cam)) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&tx)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&spriteTex)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&px)) ==
         STATUS_CONST(SUCCESS));
}

static void TestPseudo3DRoadTextAndPixel(void) {
  MODULE_TYPE(Graphics, RoadNode) nodes[4] = {
      {.position = {.x = 0.0f, .y = 0.0f, .z = 2.0f}, .halfWidth = 3.0f},
      {.position = {.x = 0.0f, .y = 0.0f, .z = 10.0f}, .halfWidth = 3.0f},
      {.position = {.x = 1.0f, .y = 0.5f, .z = 20.0f}, .halfWidth = 3.0f},
      {.position = {.x = 2.0f, .y = 1.0f, .z = 40.0f}, .halfWidth = 3.0f},
  };
  MODULE_TYPE(Graphics, RoadTrack) track = {.nodes = nodes, .count = 4U};
  MODULE_TYPE(Graphics, RoadCamera) cam = {
      .position = {.x = 0.0f, .y = 1.5f, .z = 0.0f},
      .focalLength = 1.0f,
      .nearClip = 1.0f,
      .drawDistance = 60.0f,
      .horizon = 0.45f,
  };
  MODULE_TYPE(Graphics, RoadNode) sampled = {0};
  MODULE_TYPE(Graphics, RoadProjection) proj = {0};

  assert(MODULE_CALL(Graphics, Road, TrackValidate, (&track)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Road, TrackSample, (&track, 15.0f, &sampled)) ==
         STATUS_CONST(SUCCESS));
  assert(sampled.position.x > 0.4f && sampled.position.x < 0.6f);
  assert(MODULE_CALL(Graphics, Road, Project,
                     (&cam,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 64U, .y = 48U},
                      &nodes[1], &proj)) == STATUS_CONST(SUCCESS));
  assert(proj.halfWidth > 0.0f);

  MODULE_TYPE(Graphics, RoadStyle) style =
      MODULE_CALL(Graphics, Road, StyleDefault, ());

  /* Render on PIXEL canvas + object */
  MODULE_TYPE(Graphics, Canvas) px = {0};
  MODULE_TYPE(Graphics, Canvas) objPx = {0};
  float rowDepth[48] = {0};
  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 64U,
                                                          .y = 48U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, CreatePixel,
                     (&objPx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 4U, .y = 4U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, FillPixel,
                     (&objPx, UINT32_C(0xFF00FF00))) == STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Road, RenderDepth,
                     (&px, &track, &cam, &style, rowDepth, 48U)) ==
         STATUS_CONST(SUCCESS));

  MODULE_TYPE(Graphics, RoadObject) roadObj = {
      .image = MODULE_CALL(Graphics, Sprite, Layer, (&objPx)),
      .position = {.x = 0.0f, .y = 0.0f, .z = 6.0f},
      .size = {.x = 1.0f, .y = 1.0f},
  };
  assert(MODULE_CALL(Graphics, Road, RenderObjects,
                     (&px, &cam, &roadObj, 1U, rowDepth, 48U)) ==
         STATUS_CONST(SUCCESS));

  uint32_t c = 0U;
  /* Sky at (0, 0) */
  assert(MODULE_CALL(Graphics, Canvas, GetPixel,
                     (&px,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.x = 0U, .y = 0U},
                      &c)) == STATUS_CONST(SUCCESS));
  assert(c == UINT32_C(0xFF76B8E8));

  /* Render same RoadStyle on TEXT canvas */
  MODULE_TYPE(Graphics, Canvas) tx = {0};
  assert(MODULE_CALL(Graphics, Canvas, Create,
                     (&tx,
                      (MODULE_TYPED(Tuple, Dual, UInt32)){.col = 40U,
                                                          .row = 20U})) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Road, Render, (&tx, &track, &cam, &style)) ==
         STATUS_CONST(SUCCESS));

  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&tx)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&objPx)) ==
         STATUS_CONST(SUCCESS));
  assert(MODULE_CALL(Graphics, Canvas, Destroy, (&px)) ==
         STATUS_CONST(SUCCESS));
}

int main(void) {
  TestSpriteTextAndPixel();
  TestRaycastingTextAndPixel();
  TestPseudo3DRoadTextAndPixel();
  printf("Graphics/Engines tests passed!\n");
  return 0;
}
