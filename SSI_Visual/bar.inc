#if defined _INC_SSI_VISUAL_BAR
    #endinput
#endif
#define _INC_SSI_VISUAL_BAR

#include <open.mp>
#include <SSI\collection>
#include <SSI_Visual\screen-aspect>
#include <SSI\hooks>

/**
 * Bars of a player that fill from one side as a value goes from its minimum
 * to its maximum, as the health and armour of the game do.
 *
 *     new const
 *         Bar:barid = CreatePlayerBar(playerid, 548.0, 58.0, 60.0, 9.0)
 *     ;
 *
 *     SetPlayerBarValue(playerid, barid, 75.0);
 *     ShowPlayerBar(playerid, barid);
 *
 * - A bar is a border, a background inside it and a fill over the background,
 *   three sprites, or two for a border of `0.0`. The border and the padding
 *   between the background and the fill are given in canvas rows and drawn as
 *   long across, so they look the same on every side on any screen. Once the
 *   resolution of the player is known, the bar is laid out in whole pixels and
 *   the border and the padding take the same number of pixels on every side.
 * - `BAR_ANCHOR_NONE` stretches with the canvas, as any textdraw. The other
 *   anchors keep the shape the bar has on a 16:9 screen and its distance to
 *   the left edge, the centre or the right edge in the same proportion, as the
 *   Widescreen Fix holds the HUD of the game.
 * - A hidden bar sends nothing until it is shown. A shown bar is drawn again
 *   when it changes, and when its player's game answers whether it runs the
 *   Widescreen Fix. A new value sends only the fill, nothing when it fills the
 *   same, and draws the whole bar again first when the screen of the player
 *   changed shape.
 */

/**
 * # Header
 */

#if !defined MAX_PLAYER_BARS
    #define MAX_PLAYER_BARS (Bar:16)
#endif

#if MAX_PLAYER_BARS < Bar:1 || MAX_PLAYER_BARS > Bar:(_:MAX_PLAYER_TEXT_DRAWS / 3)
    #error MAX_PLAYER_BARS must be >= 1 and <= MAX_PLAYER_TEXT_DRAWS / 3, as each bar takes three player textdraws
#endif

#if !defined BAR_DEFAULT_BORDER
    #define BAR_DEFAULT_BORDER (1.5)
#endif

#if !defined BAR_DEFAULT_BORDER_COLOUR
    #define BAR_DEFAULT_BORDER_COLOUR (0x000000FF)
#endif

#if !defined BAR_DEFAULT_BACKGROUND_COLOUR
    #define BAR_DEFAULT_BACKGROUND_COLOUR (0x5A0C0EFF)
#endif

#if !defined BAR_DEFAULT_FILL_COLOUR
    #define BAR_DEFAULT_FILL_COLOUR (0xB4191DFF)
#endif

#define INVALID_BAR_ID (Bar:-1)

/**
 * The game covers a pixel when an edge starts at or before it, so each edge of
 * a bar laid out in whole pixels sits a quarter pixel before its pixel, where
 * float error cannot push it over.
 */
#define BAR_PIXEL_EDGE (0.25)

enum BAR_DIRECTION {
    BAR_DIRECTION_RIGHT,
    BAR_DIRECTION_LEFT,
    BAR_DIRECTION_UP,
    BAR_DIRECTION_DOWN
};

enum BAR_ANCHOR {
    BAR_ANCHOR_NONE,
    BAR_ANCHOR_LEFT,
    BAR_ANCHOR_CENTRE,
    BAR_ANCHOR_RIGHT
};

static enum _:E_BAR_DATA {
    Float:E_BAR_X,
    Float:E_BAR_Y,
    Float:E_BAR_WIDTH,
    Float:E_BAR_HEIGHT,
    Float:E_BAR_BORDER,
    Float:E_BAR_PADDING,
    Float:E_BAR_MINIMUM,
    Float:E_BAR_MAXIMUM,
    Float:E_BAR_VALUE,
    BAR_DIRECTION:E_BAR_DIRECTION,
    BAR_ANCHOR:E_BAR_ANCHOR,
    E_BAR_BORDER_COLOUR,
    E_BAR_BACKGROUND_COLOUR,
    E_BAR_FILL_COLOUR,
    bool:E_BAR_SHOWN,
    Float:E_BAR_ASPECT,
    Float:E_BAR_AREA_X,
    Float:E_BAR_AREA_Y,
    Float:E_BAR_AREA_WIDTH,
    Float:E_BAR_AREA_HEIGHT,
    Float:E_BAR_FILLED,
    PlayerText:E_BAR_BORDER_TEXT_ID,
    PlayerText:E_BAR_BACKGROUND_TEXT_ID,
    PlayerText:E_BAR_FILL_TEXT_ID
};

static
    Collection:Bar[MAX_PLAYERS]<MAX_PLAYER_BARS>
;

static
    gBar[MAX_PLAYERS][MAX_PLAYER_BARS][E_BAR_DATA]
;

/**
 * # Functions
 */

/**
 * @brief      Create a bar for a player, hidden, empty, from `0` to `100`.
 *
 * @param      playerid          The player.
 * @param      x                 The left edge, in canvas columns.
 * @param      y                 The top edge, in canvas rows.
 * @param      width             The width, in canvas columns.
 * @param      height            The height, in canvas rows.
 * @param      border            How thick the border is, in canvas rows,
 *                               `0.0` for none, which takes no textdraw.
 * @param      borderColour      The border, as RGBA.
 * @param      backgroundColour  The empty part, as RGBA.
 * @param      fillColour        The fill, as RGBA.
 * @param      direction         Where the fill grows to.
 * @param      anchor            What the bar holds to on screens other than
 *                               16:9.
 *
 * @return     - the bar
 *             - `INVALID_BAR_ID` when:
 *                 + the player is not connected
 *                 + `border` is negative
 *                 + they have `MAX_PLAYER_BARS` bars already
 *                 + they have no player textdraws left
 */
forward Bar:CreatePlayerBar(playerid, Float:x, Float:y, Float:width, Float:height, Float:border = BAR_DEFAULT_BORDER, borderColour = BAR_DEFAULT_BORDER_COLOUR, backgroundColour = BAR_DEFAULT_BACKGROUND_COLOUR, fillColour = BAR_DEFAULT_FILL_COLOUR, BAR_DIRECTION:direction = BAR_DIRECTION_RIGHT, BAR_ANCHOR:anchor = BAR_ANCHOR_NONE);

/**
 * @brief      Destroy a bar of a player.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 *
 * @return     - `true` it was destroyed
 *             - `false` it does not exist
 */
forward bool:DestroyPlayerBar(playerid, Bar:barid);

/**
 * @brief      Whether a bar of a player exists.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 */
forward bool:IsValidPlayerBar(playerid, Bar:barid);

/**
 * @brief      Show a bar to its player.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 *
 * @return     - `true` it is shown
 *             - `false` it does not exist
 */
forward bool:ShowPlayerBar(playerid, Bar:barid);

/**
 * @brief      Hide a bar from its player.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 *
 * @return     - `true` it is hidden
 *             - `false` it does not exist
 */
forward bool:HidePlayerBar(playerid, Bar:barid);

/**
 * @brief      Whether a bar is shown to its player.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 */
forward bool:IsPlayerBarShown(playerid, Bar:barid);

/**
 * @brief      Set the value of a bar, kept within its range.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 * @param      value     The value.
 *
 * @return     - `true` it was set
 *             - `false` the bar does not exist
 */
forward bool:SetPlayerBarValue(playerid, Bar:barid, Float:value);

/**
 * @brief      The value of a bar.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 *
 * @return     - the value
 *             - `0.0` the bar does not exist
 */
forward Float:GetPlayerBarValue(playerid, Bar:barid);

/**
 * @brief      Set the values at which a bar is empty and full. Its value is
 *             kept within them.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 * @param      minimum   The value of an empty bar.
 * @param      maximum   The value of a full bar.
 *
 * @return     - `true` it was set
 *             - `false` the bar does not exist, or `maximum` is not above
 *               `minimum`
 */
forward bool:SetPlayerBarRange(playerid, Bar:barid, Float:minimum, Float:maximum);

/**
 * @brief      The values at which a bar is empty and full.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 * @param      minimum   The value of an empty bar.
 * @param      maximum   The value of a full bar.
 *
 * @return     - `true` they were read
 *             - `false` the bar does not exist
 */
forward bool:GetPlayerBarRange(playerid, Bar:barid, &Float:minimum, &Float:maximum);

/**
 * @brief      Paint a bar, as RGBA.
 *
 * @param      playerid    The player.
 * @param      barid       The bar.
 * @param      border      The border.
 * @param      background  The empty part.
 * @param      fill        The fill.
 *
 * @return     - `true` it was painted
 *             - `false` the bar does not exist
 */
forward bool:SetPlayerBarColours(playerid, Bar:barid, border, background, fill);

/**
 * @brief      The colours of a bar, as RGBA.
 *
 * @param      playerid    The player.
 * @param      barid       The bar.
 * @param      border      The border.
 * @param      background  The empty part.
 * @param      fill        The fill.
 *
 * @return     - `true` they were read
 *             - `false` the bar does not exist
 */
forward bool:GetPlayerBarColours(playerid, Bar:barid, &border, &background, &fill);

/**
 * @brief      Move a bar.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 * @param      x         The left edge, in canvas columns.
 * @param      y         The top edge, in canvas rows.
 *
 * @return     - `true` it was moved
 *             - `false` the bar does not exist
 */
forward bool:SetPlayerBarPosition(playerid, Bar:barid, Float:x, Float:y);

/**
 * @brief      Where a bar was put, as it is drawn on a 16:9 screen.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 * @param      x         The left edge, in canvas columns.
 * @param      y         The top edge, in canvas rows.
 *
 * @return     - `true` it was read
 *             - `false` the bar does not exist
 */
forward bool:GetPlayerBarPosition(playerid, Bar:barid, &Float:x, &Float:y);

/**
 * @brief      Resize a bar.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 * @param      width     The width, in canvas columns.
 * @param      height    The height, in canvas rows.
 *
 * @return     - `true` it was resized
 *             - `false` the bar does not exist
 */
forward bool:SetPlayerBarSize(playerid, Bar:barid, Float:width, Float:height);

/**
 * @brief      The size given to a bar, as it is drawn on a 16:9 screen.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 * @param      width     The width, in canvas columns.
 * @param      height    The height, in canvas rows.
 *
 * @return     - `true` it was read
 *             - `false` the bar does not exist
 */
forward bool:GetPlayerBarSize(playerid, Bar:barid, &Float:width, &Float:height);

/**
 * @brief      Set how thick the border of a bar is, `0.0` for none, which
 *             takes no textdraw. A border given to a bar without one makes its
 *             boxes again, so that the border is drawn under them.
 *
 * @param      playerid   The player.
 * @param      barid      The bar.
 * @param      thickness  The thickness, in canvas rows.
 *
 * @return     - `true` it was set
 *             - `false` when:
 *                 + the bar does not exist
 *                 + `thickness` is negative
 *                 + a new border found no player textdraws left
 */
forward bool:SetPlayerBarBorder(playerid, Bar:barid, Float:thickness);

/**
 * @brief      How thick the border of a bar is, in canvas rows.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 *
 * @return     - the thickness
 *             - `0.0` the bar does not exist
 */
forward Float:GetPlayerBarBorder(playerid, Bar:barid);

/**
 * @brief      Set the gap between the background of a bar and its fill.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 * @param      padding   The gap, in canvas rows.
 *
 * @return     - `true` it was set
 *             - `false` the bar does not exist, or `padding` is negative
 */
forward bool:SetPlayerBarPadding(playerid, Bar:barid, Float:padding);

/**
 * @brief      The gap between the background of a bar and its fill, in canvas
 *             rows.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 *
 * @return     - the gap
 *             - `0.0` the bar does not exist
 */
forward Float:GetPlayerBarPadding(playerid, Bar:barid);

/**
 * @brief      Set where the fill of a bar grows to.
 *
 * @param      playerid   The player.
 * @param      barid      The bar.
 * @param      direction  The direction.
 *
 * @return     - `true` it was set
 *             - `false` the bar does not exist
 */
forward bool:SetPlayerBarDirection(playerid, Bar:barid, BAR_DIRECTION:direction);

/**
 * @brief      Where the fill of a bar grows to.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 *
 * @return     - the direction
 *             - `BAR_DIRECTION_RIGHT` the bar does not exist
 */
forward BAR_DIRECTION:GetPlayerBarDirection(playerid, Bar:barid);

/**
 * @brief      Set what a bar holds to on screens other than 16:9.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 * @param      anchor    The anchor.
 *
 * @return     - `true` it was set
 *             - `false` the bar does not exist
 */
forward bool:SetPlayerBarAnchor(playerid, Bar:barid, BAR_ANCHOR:anchor);

/**
 * @brief      What a bar holds to on screens other than 16:9.
 *
 * @param      playerid  The player.
 * @param      barid     The bar.
 *
 * @return     - the anchor
 *             - `BAR_ANCHOR_NONE` the bar does not exist
 */
forward BAR_ANCHOR:GetPlayerBarAnchor(playerid, Bar:barid);

/**
 * # Internal
 */

static stock PlayerText:CreateBoxInternal(playerid, colour) {
    new const
        PlayerText:textid = CreatePlayerTextDraw(playerid, 0.0, 0.0, "LD_DUAL:white")
    ;

    PlayerTextDrawFont(playerid, textid, TEXT_DRAW_FONT_SPRITE_DRAW);
    PlayerTextDrawColour(playerid, textid, colour);

    return textid;
}

/**
 * Makes the boxes of a bar in its colours, the border first so that it is
 * drawn under the others, and none for a border of `0.0`.
 */
static stock bool:CreateBoxesInternal(playerid, Bar:barid, bool:bordered) {
    new const
        PlayerText:borderid = bordered ? CreateBoxInternal(playerid, gBar[playerid][barid][E_BAR_BORDER_COLOUR]) : INVALID_PLAYER_TEXT_DRAW,
        PlayerText:backgroundid = CreateBoxInternal(playerid, gBar[playerid][barid][E_BAR_BACKGROUND_COLOUR]),
        PlayerText:fillid = CreateBoxInternal(playerid, gBar[playerid][barid][E_BAR_FILL_COLOUR])
    ;

    if ((bordered && borderid == INVALID_PLAYER_TEXT_DRAW) || backgroundid == INVALID_PLAYER_TEXT_DRAW || fillid == INVALID_PLAYER_TEXT_DRAW) {
        PlayerTextDrawDestroy(playerid, borderid);
        PlayerTextDrawDestroy(playerid, backgroundid);
        PlayerTextDrawDestroy(playerid, fillid);

        return false;
    }

    gBar[playerid][barid][E_BAR_BORDER_TEXT_ID] = borderid;
    gBar[playerid][barid][E_BAR_BACKGROUND_TEXT_ID] = backgroundid;
    gBar[playerid][barid][E_BAR_FILL_TEXT_ID] = fillid;

    return true;
}

static stock DrawBoxInternal(playerid, PlayerText:textid, Float:x, Float:y, Float:width, Float:height) {
    PlayerTextDrawSetPos(playerid, textid, x, y);
    PlayerTextDrawTextSize(playerid, textid, width, height);
    PlayerTextDrawShow(playerid, textid);
}

static stock Float:KeepInRangeInternal(playerid, Bar:barid, Float:value) {
    new const
        Float:minimum = gBar[playerid][barid][E_BAR_MINIMUM],
        Float:maximum = gBar[playerid][barid][E_BAR_MAXIMUM]
    ;

    if (value < minimum) {
        return minimum;
    }

    if (value > maximum) {
        return maximum;
    }

    return value;
}

static stock FillInternal(playerid, Bar:barid) {
    new const
        Float:minimum = gBar[playerid][barid][E_BAR_MINIMUM],
        Float:share = (gBar[playerid][barid][E_BAR_VALUE] - minimum) / (gBar[playerid][barid][E_BAR_MAXIMUM] - minimum),
        PlayerText:textid = gBar[playerid][barid][E_BAR_FILL_TEXT_ID]
    ;

    if (share == gBar[playerid][barid][E_BAR_FILLED]) {
        return;
    }

    gBar[playerid][barid][E_BAR_FILLED] = share;

    if (share == 0.0) {
        PlayerTextDrawHide(playerid, textid);

        return;
    }

    new
        Float:x = gBar[playerid][barid][E_BAR_AREA_X],
        Float:y = gBar[playerid][barid][E_BAR_AREA_Y],
        Float:width = gBar[playerid][barid][E_BAR_AREA_WIDTH],
        Float:height = gBar[playerid][barid][E_BAR_AREA_HEIGHT]
    ;

    switch (gBar[playerid][barid][E_BAR_DIRECTION]) {
        case BAR_DIRECTION_RIGHT: {
            width *= share;
        }
        case BAR_DIRECTION_LEFT: {
            x += width * (1.0 - share);
            width *= share;
        }
        case BAR_DIRECTION_UP: {
            y += height * (1.0 - share);
            height *= share;
        }
        case BAR_DIRECTION_DOWN: {
            height *= share;
        }
    }

    DrawBoxInternal(playerid, textid, x, y, width, height);
}

static stock DrawInternal(playerid, Bar:barid) {
    if (!gBar[playerid][barid][E_BAR_SHOWN]) {
        return;
    }

    new const
        Float:aspect = GetPlayerScreenAspect(playerid),
        BAR_ANCHOR:anchor = gBar[playerid][barid][E_BAR_ANCHOR],
        Float:scale = (anchor == BAR_ANCHOR_NONE) ? 1.0 : SCREEN_ASPECT_DEFAULT / aspect
    ;

    new
        Float:pivot
    ;

    switch (anchor) {
        case BAR_ANCHOR_CENTRE: {
            pivot = SCREEN_CANVAS_WIDTH / 2.0;
        }
        case BAR_ANCHOR_RIGHT: {
            pivot = SCREEN_CANVAS_WIDTH;
        }
        default: {}
    }

    new
        Float:x = pivot + (gBar[playerid][barid][E_BAR_X] - pivot) * scale,
        Float:y = gBar[playerid][barid][E_BAR_Y],
        Float:width = gBar[playerid][barid][E_BAR_WIDTH] * scale,
        Float:height = gBar[playerid][barid][E_BAR_HEIGHT],
        Float:border = gBar[playerid][barid][E_BAR_BORDER],
        Float:borderAcross = GetColumnsForRows(border, aspect),
        Float:padding = gBar[playerid][barid][E_BAR_PADDING],
        Float:paddingAcross = GetColumnsForRows(padding, aspect),
        screenWidth,
        screenHeight
    ;

    if (GetPlayerScreenSize(playerid, screenWidth, screenHeight)) {
        new const
            Float:across = float(screenWidth) / SCREEN_CANVAS_WIDTH,
            Float:down = float(screenHeight) / SCREEN_CANVAS_HEIGHT,
            left = floatround(x * across),
            top = floatround(y * down),
            right = floatround((x + width) * across),
            bottom = floatround((y + height) * down),
            borderPixels = (border > 0.0) ? max(1, floatround(border * down)) : 0,
            paddingPixels = (padding > 0.0) ? max(1, floatround(padding * down)) : 0
        ;

        x = (float(left) - BAR_PIXEL_EDGE) / across;
        y = (float(top) - BAR_PIXEL_EDGE) / down;
        width = float(right - left) / across;
        height = float(bottom - top) / down;
        borderAcross = float(borderPixels) / across;
        border = float(borderPixels) / down;
        paddingAcross = float(paddingPixels) / across;
        padding = float(paddingPixels) / down;
    }

    new const
        Float:backgroundX = x + borderAcross,
        Float:backgroundY = y + border,
        Float:backgroundWidth = width - borderAcross * 2.0,
        Float:backgroundHeight = height - border * 2.0
    ;

    gBar[playerid][barid][E_BAR_ASPECT] = aspect;
    gBar[playerid][barid][E_BAR_AREA_X] = backgroundX + paddingAcross;
    gBar[playerid][barid][E_BAR_AREA_Y] = backgroundY + padding;
    gBar[playerid][barid][E_BAR_AREA_WIDTH] = backgroundWidth - paddingAcross * 2.0;
    gBar[playerid][barid][E_BAR_AREA_HEIGHT] = backgroundHeight - padding * 2.0;
    gBar[playerid][barid][E_BAR_FILLED] = -1.0;

    if (border > 0.0) {
        DrawBoxInternal(playerid, gBar[playerid][barid][E_BAR_BORDER_TEXT_ID], x, y, width, height);
    }

    DrawBoxInternal(playerid, gBar[playerid][barid][E_BAR_BACKGROUND_TEXT_ID], backgroundX, backgroundY, backgroundWidth, backgroundHeight);
    FillInternal(playerid, barid);
}

/**
 * # External
 */

stock Bar:CreatePlayerBar(playerid, Float:x, Float:y, Float:width, Float:height, Float:border = BAR_DEFAULT_BORDER, borderColour = BAR_DEFAULT_BORDER_COLOUR, backgroundColour = BAR_DEFAULT_BACKGROUND_COLOUR, fillColour = BAR_DEFAULT_FILL_COLOUR, BAR_DIRECTION:direction = BAR_DIRECTION_RIGHT, BAR_ANCHOR:anchor = BAR_ANCHOR_NONE) {
    if (!IsPlayerConnected(playerid)) {
        return INVALID_BAR_ID;
    }

    if (border < 0.0) {
        return INVALID_BAR_ID;
    }

    new const
        Bar:barid = Collection_Alloc(Bar[playerid])
    ;

    if (barid == INVALID_BAR_ID) {
        return INVALID_BAR_ID;
    }

    gBar[playerid][barid][E_BAR_X] = x;
    gBar[playerid][barid][E_BAR_Y] = y;
    gBar[playerid][barid][E_BAR_WIDTH] = width;
    gBar[playerid][barid][E_BAR_HEIGHT] = height;
    gBar[playerid][barid][E_BAR_BORDER] = border;
    gBar[playerid][barid][E_BAR_PADDING] = 0.0;
    gBar[playerid][barid][E_BAR_MINIMUM] = 0.0;
    gBar[playerid][barid][E_BAR_MAXIMUM] = 100.0;
    gBar[playerid][barid][E_BAR_VALUE] = 0.0;
    gBar[playerid][barid][E_BAR_DIRECTION] = direction;
    gBar[playerid][barid][E_BAR_ANCHOR] = anchor;
    gBar[playerid][barid][E_BAR_BORDER_COLOUR] = borderColour;
    gBar[playerid][barid][E_BAR_BACKGROUND_COLOUR] = backgroundColour;
    gBar[playerid][barid][E_BAR_FILL_COLOUR] = fillColour;
    gBar[playerid][barid][E_BAR_SHOWN] = false;

    if (!CreateBoxesInternal(playerid, barid, border > 0.0)) {
        Collection_Remove(Bar[playerid], barid);

        return INVALID_BAR_ID;
    }

    return barid;
}

stock bool:DestroyPlayerBar(playerid, Bar:barid) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    PlayerTextDrawDestroy(playerid, gBar[playerid][barid][E_BAR_BORDER_TEXT_ID]);
    PlayerTextDrawDestroy(playerid, gBar[playerid][barid][E_BAR_BACKGROUND_TEXT_ID]);
    PlayerTextDrawDestroy(playerid, gBar[playerid][barid][E_BAR_FILL_TEXT_ID]);

    return Collection_Remove(Bar[playerid], barid);
}

stock bool:IsValidPlayerBar(playerid, Bar:barid) {
    return Collection_Contains(Bar[playerid], barid);
}

stock bool:ShowPlayerBar(playerid, Bar:barid) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    gBar[playerid][barid][E_BAR_SHOWN] = true;
    DrawInternal(playerid, barid);

    return true;
}

stock bool:HidePlayerBar(playerid, Bar:barid) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    gBar[playerid][barid][E_BAR_SHOWN] = false;

    PlayerTextDrawHide(playerid, gBar[playerid][barid][E_BAR_BORDER_TEXT_ID]);
    PlayerTextDrawHide(playerid, gBar[playerid][barid][E_BAR_BACKGROUND_TEXT_ID]);
    PlayerTextDrawHide(playerid, gBar[playerid][barid][E_BAR_FILL_TEXT_ID]);

    return true;
}

stock bool:IsPlayerBarShown(playerid, Bar:barid) {
    return IsValidPlayerBar(playerid, barid) && gBar[playerid][barid][E_BAR_SHOWN];
}

stock bool:SetPlayerBarValue(playerid, Bar:barid, Float:value) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    gBar[playerid][barid][E_BAR_VALUE] = KeepInRangeInternal(playerid, barid, value);

    if (!gBar[playerid][barid][E_BAR_SHOWN]) {
        return true;
    }

    if (floatabs(GetPlayerScreenAspect(playerid) - gBar[playerid][barid][E_BAR_ASPECT]) > SCREEN_ASPECT_SLACK) {
        DrawInternal(playerid, barid);
    } else {
        FillInternal(playerid, barid);
    }

    return true;
}

stock Float:GetPlayerBarValue(playerid, Bar:barid) {
    return IsValidPlayerBar(playerid, barid) ? gBar[playerid][barid][E_BAR_VALUE] : 0.0;
}

stock bool:SetPlayerBarRange(playerid, Bar:barid, Float:minimum, Float:maximum) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    if (maximum <= minimum) {
        return false;
    }

    gBar[playerid][barid][E_BAR_MINIMUM] = minimum;
    gBar[playerid][barid][E_BAR_MAXIMUM] = maximum;
    gBar[playerid][barid][E_BAR_VALUE] = KeepInRangeInternal(playerid, barid, gBar[playerid][barid][E_BAR_VALUE]);

    DrawInternal(playerid, barid);

    return true;
}

stock bool:GetPlayerBarRange(playerid, Bar:barid, &Float:minimum, &Float:maximum) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    minimum = gBar[playerid][barid][E_BAR_MINIMUM];
    maximum = gBar[playerid][barid][E_BAR_MAXIMUM];

    return true;
}

stock bool:SetPlayerBarColours(playerid, Bar:barid, border, background, fill) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    gBar[playerid][barid][E_BAR_BORDER_COLOUR] = border;
    gBar[playerid][barid][E_BAR_BACKGROUND_COLOUR] = background;
    gBar[playerid][barid][E_BAR_FILL_COLOUR] = fill;

    PlayerTextDrawColour(playerid, gBar[playerid][barid][E_BAR_BORDER_TEXT_ID], border);
    PlayerTextDrawColour(playerid, gBar[playerid][barid][E_BAR_BACKGROUND_TEXT_ID], background);
    PlayerTextDrawColour(playerid, gBar[playerid][barid][E_BAR_FILL_TEXT_ID], fill);

    DrawInternal(playerid, barid);

    return true;
}

stock bool:GetPlayerBarColours(playerid, Bar:barid, &border, &background, &fill) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    border = gBar[playerid][barid][E_BAR_BORDER_COLOUR];
    background = gBar[playerid][barid][E_BAR_BACKGROUND_COLOUR];
    fill = gBar[playerid][barid][E_BAR_FILL_COLOUR];

    return true;
}

stock bool:SetPlayerBarPosition(playerid, Bar:barid, Float:x, Float:y) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    gBar[playerid][barid][E_BAR_X] = x;
    gBar[playerid][barid][E_BAR_Y] = y;

    DrawInternal(playerid, barid);

    return true;
}

stock bool:GetPlayerBarPosition(playerid, Bar:barid, &Float:x, &Float:y) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    x = gBar[playerid][barid][E_BAR_X];
    y = gBar[playerid][barid][E_BAR_Y];

    return true;
}

stock bool:SetPlayerBarSize(playerid, Bar:barid, Float:width, Float:height) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    gBar[playerid][barid][E_BAR_WIDTH] = width;
    gBar[playerid][barid][E_BAR_HEIGHT] = height;

    DrawInternal(playerid, barid);

    return true;
}

stock bool:GetPlayerBarSize(playerid, Bar:barid, &Float:width, &Float:height) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    width = gBar[playerid][barid][E_BAR_WIDTH];
    height = gBar[playerid][barid][E_BAR_HEIGHT];

    return true;
}

stock bool:SetPlayerBarBorder(playerid, Bar:barid, Float:thickness) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    if (thickness < 0.0) {
        return false;
    }

    if (thickness > 0.0 && gBar[playerid][barid][E_BAR_BORDER] == 0.0) {
        new const
            PlayerText:backgroundid = gBar[playerid][barid][E_BAR_BACKGROUND_TEXT_ID],
            PlayerText:fillid = gBar[playerid][barid][E_BAR_FILL_TEXT_ID]
        ;

        if (!CreateBoxesInternal(playerid, barid, true)) {
            return false;
        }

        PlayerTextDrawDestroy(playerid, backgroundid);
        PlayerTextDrawDestroy(playerid, fillid);
    }

    if (thickness == 0.0) {
        PlayerTextDrawDestroy(playerid, gBar[playerid][barid][E_BAR_BORDER_TEXT_ID]);

        gBar[playerid][barid][E_BAR_BORDER_TEXT_ID] = INVALID_PLAYER_TEXT_DRAW;
    }

    gBar[playerid][barid][E_BAR_BORDER] = thickness;

    DrawInternal(playerid, barid);

    return true;
}

stock Float:GetPlayerBarBorder(playerid, Bar:barid) {
    return IsValidPlayerBar(playerid, barid) ? gBar[playerid][barid][E_BAR_BORDER] : 0.0;
}

stock bool:SetPlayerBarPadding(playerid, Bar:barid, Float:padding) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    if (padding < 0.0) {
        return false;
    }

    gBar[playerid][barid][E_BAR_PADDING] = padding;

    DrawInternal(playerid, barid);

    return true;
}

stock Float:GetPlayerBarPadding(playerid, Bar:barid) {
    return IsValidPlayerBar(playerid, barid) ? gBar[playerid][barid][E_BAR_PADDING] : 0.0;
}

stock bool:SetPlayerBarDirection(playerid, Bar:barid, BAR_DIRECTION:direction) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    gBar[playerid][barid][E_BAR_DIRECTION] = direction;

    DrawInternal(playerid, barid);

    return true;
}

stock BAR_DIRECTION:GetPlayerBarDirection(playerid, Bar:barid) {
    return IsValidPlayerBar(playerid, barid) ? gBar[playerid][barid][E_BAR_DIRECTION] : BAR_DIRECTION_RIGHT;
}

stock bool:SetPlayerBarAnchor(playerid, Bar:barid, BAR_ANCHOR:anchor) {
    if (!IsValidPlayerBar(playerid, barid)) {
        return false;
    }

    gBar[playerid][barid][E_BAR_ANCHOR] = anchor;

    DrawInternal(playerid, barid);

    return true;
}

stock BAR_ANCHOR:GetPlayerBarAnchor(playerid, Bar:barid) {
    return IsValidPlayerBar(playerid, barid) ? gBar[playerid][barid][E_BAR_ANCHOR] : BAR_ANCHOR_NONE;
}

/**
 * # Calls
 */

hook OnPlayerDisconnect(playerid, reason) {
    Collection_Clear(Bar[playerid]);

    return 1;
}

hook OnPlayerWidescreenFixChecked(playerid, SCREEN_FIX:fix) {
    foreach (new Bar:barid : Bar[playerid]) {
        DrawInternal(playerid, barid);
    }

    return 1;
}

hook OnPlayerScreenSizeFound(playerid, width, height) {
    foreach (new Bar:barid : Bar[playerid]) {
        DrawInternal(playerid, barid);
    }

    return 1;
}
