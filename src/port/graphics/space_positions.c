/* Where the enhanced renderer draws space objects: sprites at the view's
 * unrounded projection, and thrusters on their owners as drawn. */
#include "game.h"

/* draw_sorted_objects_to_buffer: where an object is drawn. The projection is
 * redone in floating point and trusted only when it rounds to the game's own
 * position; a thruster takes the place SdlPlaceThruster gave it. */
void SdlEnhancedObjectPosition(short object, float *x, float *y)
{
    int objectClass;
    short projectedX;
    short projectedY;

    objectClass = g_aeObjectClass[object];
    *x = (float)(short)(
        g_asObjectScreenX[object] + g_15_nStoredScreenViewCentreX);
    *y = (float)(short)(
        g_asObjectScreenY[object] + g_37_nViewCenterY);
    if (objectClass != OBJECT_CLASS_NULL &&
        objectClass != OBJECT_CLASS_FIXED_OBJECT &&
        object != g_nNavPointerObject &&
        g_aObjectViewPosition[object].z != 0) {
        /* transform_objects_to_your_view's divide, which truncates toward
         * zero (issue #62). */
        projectedX = (short)DivideFixed(
            MultiplyFixed(g_nScreenWidth >> 1,
                          g_aObjectViewPosition[object].x),
            g_aObjectViewPosition[object].z);
        projectedY = (short)DivideFixed(
            MultiplyFixed(g_nScreenWidth >> 1,
                          g_aObjectViewPosition[object].y),
            g_aObjectViewPosition[object].z);
        if (projectedX == g_asObjectScreenX[object] &&
            projectedY == g_asObjectScreenY[object]) {
            *x =
                (float)g_15_nStoredScreenViewCentreX +
                (float)(((double)(g_nScreenWidth & ~1) * 0.5 *
                         g_aObjectViewPosition[object].x) /
                        g_aObjectViewPosition[object].z);
            *y =
                (float)g_37_nViewCenterY +
                (float)(((double)(g_nScreenWidth & ~1) * 0.5 *
                         g_aObjectViewPosition[object].y) /
                        g_aObjectViewPosition[object].z);
        }
    } else if (objectClass == OBJECT_CLASS_FIXED_OBJECT &&
               g_asObjectType[object] == OBJECT_DATA_THRUSTERS) {
        SdlGetThrusterScreenPosition(object, x, y);
    }
}

/* reposition_fixed_child_objects, for a thruster: its anchor on the owner as
 * the enhanced layer draws the owner, at its unrounded position and scale.
 * right and up are the game's offsets at the owner's 8.8 scale, angle the
 * owner's screen angle. */
void SdlPlaceThruster(short child, short owner, short angle, int right, int up)
{
    int fixedCosine;
    int fixedSine;
    float attachmentRight;
    float attachmentUp;
    float cosineFloat;
    float parentScreenX;
    float parentScreenY;
    float sineFloat;
    float ownerExactScale;

    parentScreenX =
        (float)g_15_nStoredScreenViewCentreX +
        (float)(((double)(g_nScreenWidth & ~1) *
                 0.5 *
                 g_aObjectViewPosition[owner].x) /
                g_aObjectViewPosition[owner].z);
    parentScreenY =
        (float)g_37_nViewCenterY +
        (float)(((double)(g_nScreenWidth & ~1) *
                 0.5 *
                 g_aObjectViewPosition[owner].y) /
                g_aObjectViewPosition[owner].z);
    GetRLETransformTrig((int)angle * 10, &fixedCosine, &fixedSine);
    cosineFloat = (float)fixedCosine / 65536.0f;
    sineFloat = (float)fixedSine / 65536.0f;
    ownerExactScale = SdlGetObjectScreenScale(owner, g_asObjectScreenScale[owner]);
    attachmentRight = (float)right / 256.0f;
    attachmentUp = (float)up / 256.0f;
    if (g_asObjectScreenScale[owner] > 0) {
        attachmentRight *= ownerExactScale /
                           g_asObjectScreenScale[owner];
        attachmentUp *= ownerExactScale /
                        g_asObjectScreenScale[owner];
    }
    SdlSetThrusterScreenPosition(
        child,
        parentScreenX + attachmentRight * cosineFloat -
            attachmentUp * sineFloat,
        parentScreenY + attachmentRight * sineFloat +
            attachmentUp * cosineFloat);
}
