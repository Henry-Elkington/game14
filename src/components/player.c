#include "player.h"

#include <math.h>
#include <stdbool.h>

#include "framework.h"
#include "raymath.h"

enum { INPUT_FORWARD = 1 << 0, INPUT_BACK = 1 << 1, INPUT_LEFT = 1 << 2, INPUT_RIGHT = 1 << 3 };

typedef struct {
    int move_mask;
    bool jump_pressed;
    bool run_down;
    bool crouch_down;
    bool crouch_released;
} PlayerInput;

typedef struct {
    PlayerInput input;
    Vector3 desired_dir;
    Vector3 attempted_delta;
    bool started_grounded;
    bool long_jump;
} PlayerFrame;

static const float PLAYER_RADIUS = 0.42f;
static const float PLAYER_HEIGHT = 0.84f;
static const float PLAYER_FIXED_DT = 1.0f / 120.0f;
static const float PLAYER_GRAVITY = 22.0f;
static const float PLAYER_WALK_SPEED = 5.0f;
static const float PLAYER_RUN_SPEED = 8.0f;
static const float PLAYER_CROUCH_SPEED = 2.0f;
static const float PLAYER_JUMP_FORCE = 10.0f;
static const float PLAYER_LONG_JUMP_FORCE = PLAYER_JUMP_FORCE * 0.8f;
static const float PLAYER_LONG_JUMP_SPEED = 15.0f;
static const int PLAYER_LONG_JUMP_WINDOW_FRAMES = 100;
static const float PLAYER_GROUND_ACCEL = 85.0f;
static const float PLAYER_AIR_ACCEL = 15.0f;
static const float PLAYER_GROUND_FRICTION = 0.96f;
static const float PLAYER_AIR_DRAG = 0.999f;
static const float PLAYER_CONTROL = 15.0f;
static const float PLAYER_SLIDE_START_SPEED = 6.0f;
static const float PLAYER_SLIDE_END_SPEED = 3.5f;
static const float PLAYER_SLIDE_FRICTION = 0.995f;
static const float PLAYER_SLIDE_CONTROL = 1.5f;
static const float PLAYER_SLIDE_ENTER_BOOST = 2.5f;
static const float PLAYER_LEDGE_CLIMB_TIME = 0.2f;
static const float PLAYER_LEDGE_JUMP_PUSH = 8.5f;
static const float PLAYER_LEDGE_JUMP_UP = 10.0f;
static const float PLAYER_LEDGE_DROP_SPEED = -6.0f;
static const int PLAYER_LEDGE_REGRAB_COOLDOWN_FRAMES = 12;
static const float PLAYER_WALL_JUMP_PUSH = 9.0f;
static const float PLAYER_WALL_JUMP_UP = 10.0f;

// read player input
static PlayerInput ReadPlayerInput(void) {
    PlayerInput input = {0};
    bool left_ctrl_down = false;
    bool right_ctrl_down = false;

    if (IsKeyDown(KEY_W)) {
        input.move_mask |= INPUT_FORWARD;
    }
    if (IsKeyDown(KEY_S)) {
        input.move_mask |= INPUT_BACK;
    }
    if (IsKeyDown(KEY_A)) {
        input.move_mask |= INPUT_LEFT;
    }
    if (IsKeyDown(KEY_D)) {
        input.move_mask |= INPUT_RIGHT;
    }

    input.jump_pressed = IsKeyPressed(KEY_SPACE);
    input.run_down = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    left_ctrl_down = IsKeyDown(KEY_LEFT_CONTROL);
    right_ctrl_down = IsKeyDown(KEY_RIGHT_CONTROL);
    input.crouch_down = left_ctrl_down || right_ctrl_down;
    input.crouch_released = !input.crouch_down && (IsKeyReleased(KEY_LEFT_CONTROL) || IsKeyReleased(KEY_RIGHT_CONTROL));
    return input;
}

// get grounded move speed
static float GroundMoveSpeed(PlayerInput input) {
    if (input.crouch_down) {
        return PLAYER_CROUCH_SPEED;
    }
    if (input.run_down) {
        return PLAYER_RUN_SPEED;
    }
    return PLAYER_WALK_SPEED;
}

// pick the target move speed
static float DesiredMoveSpeed(PlayerInput input) {
    if (player.grounded) {
        return GroundMoveSpeed(input);
    }
    return PLAYER_RUN_SPEED;
}

// get flat speed
static float HorizontalSpeed(Vector3 velocity) {
    return sqrtf(velocity.x * velocity.x + velocity.z * velocity.z);
}

// check for flat direction
static bool HasHorizontalDirection(Vector3 direction) {
    return direction.x * direction.x + direction.z * direction.z > 0.0001f;
}

// flatten and normalize
static Vector3 NormalizeHorizontalOrZero(Vector3 direction) {
    direction.y = 0.0f;
    if (!HasHorizontalDirection(direction)) {
        return (Vector3){0.0f, 0.0f, 0.0f};
    }
    return Vector3Normalize(direction);
}

// turn input into move dir
static Vector3 MakeMoveDirection(int input_mask) {
    Vector3 move = {0.0f, 0.0f, 0.0f};
    Vector3 forward = GameCameraGetMoveForward();
    Vector3 right = GameCameraGetMoveRight();

    if (input_mask & INPUT_FORWARD) {
        move = Vector3Add(move, forward);
    }
    if (input_mask & INPUT_BACK) {
        move = Vector3Subtract(move, forward);
    }
    if (input_mask & INPUT_RIGHT) {
        move = Vector3Add(move, right);
    }
    if (input_mask & INPUT_LEFT) {
        move = Vector3Subtract(move, right);
    }

    if (Vector3LengthSqr(move) <= 0.0001f) {
        return (Vector3){0.0f, 0.0f, 0.0f};
    }

    move.y = 0.0f;
    return Vector3Normalize(move);
}

// build bounds from feet pos
static BoundingBox MakePlayerBounds(Vector3 position) {
    BoundingBox bounds = {
        .min = {position.x - PLAYER_RADIUS, position.y, position.z - PLAYER_RADIUS},
        .max = {position.x + PLAYER_RADIUS, position.y + PLAYER_HEIGHT, position.z + PLAYER_RADIUS},
    };
    return bounds;
}

// get current player bounds
static BoundingBox PlayerBounds(void) {
    return MakePlayerBounds(player.position);
}

// move player to bounds center
static void SetPlayerBoundsPosition(BoundingBox bounds) {
    player.position.x = (bounds.min.x + bounds.max.x) * 0.5f;
    player.position.y = bounds.min.y;
    player.position.z = (bounds.min.z + bounds.max.z) * 0.5f;
}

// turn dir into yaw
static float YawFromDirection(Vector3 direction) {
    return atan2f(direction.x, direction.z);
}

// get forward from yaw
static Vector3 FacingForward(void) {
    return (Vector3){sinf(player.facing_yaw), 0.0f, cosf(player.facing_yaw)};
}

// face the move dir
static void UpdateFacing(void) {
    Vector3 move_direction = {player.velocity.x, 0.0f, player.velocity.z};
    if (Vector3LengthSqr(move_direction) <= 0.0001f) {
        move_direction = player.dir;
    }
    if (Vector3LengthSqr(move_direction) <= 0.0001f) {
        return;
    }

    float target_yaw = atan2f(move_direction.x, move_direction.z);
    float delta = target_yaw - player.facing_yaw;
    while (delta > PI) {
        delta -= 2.0f * PI;
    }
    while (delta < -PI) {
        delta += 2.0f * PI;
    }

    player.facing_yaw += delta;
}

// start ledge hang
static void BeginLedgeHang(CollisionLedgeGrab ledge_grab) {
    player.position = ledge_grab.hang_position;
    player.ledge_hang_position = ledge_grab.hang_position;
    player.ledge_stand_position = ledge_grab.stand_position;
    player.velocity = (Vector3){0.0f, 0.0f, 0.0f};
    player.dir = ledge_grab.facing;
    player.facing_yaw = YawFromDirection(ledge_grab.facing);
    player.grounded = false;
    player.state = PLAYER_STATE_LEDGE_HANG;
    player.climb_t = 0.0f;
    player.ledge_regrab_cooldown_frames = 0;
}

// check if slide can start
static bool CanStartSlide(PlayerInput input) {
    return player.grounded && input.crouch_down && HorizontalSpeed(player.velocity) >= PLAYER_SLIDE_START_SPEED;
}

// set grounded move flags
static void SetGroundedMoveFlags(PlayerInput input) {
    player.crouching = input.crouch_down;
    player.running = input.run_down && !input.crouch_down;
}

// clear grounded only flags
static void ClearAirMoveFlags(void) {
    player.crouch_jump_window_frames = 0;
    player.crouching = false;
    player.running = false;
}

// find a usable move dir
static Vector3 ResolveMoveDirection(Vector3 preferred_dir) {
    Vector3 direction = NormalizeHorizontalOrZero(preferred_dir);

    if (!HasHorizontalDirection(direction)) {
        direction = NormalizeHorizontalOrZero(player.dir);
    }
    if (!HasHorizontalDirection(direction)) {
        direction = FacingForward();
    }

    return direction;
}

// switch into air state
static void BeginAirborne(void) {
    player.grounded = false;
    player.crouching = false;
    player.running = false;
    player.state = PLAYER_STATE_AIRBORNE;
}

// start a normal jump
static void BeginJump(void) {
    player.velocity.y = PLAYER_JUMP_FORCE;
    BeginAirborne();
}

// start a long jump
static void BeginLongJump(Vector3 desired_dir) {
    Vector3 long_jump_dir = ResolveMoveDirection(desired_dir);

    player.velocity.x = long_jump_dir.x * PLAYER_LONG_JUMP_SPEED;
    player.velocity.z = long_jump_dir.z * PLAYER_LONG_JUMP_SPEED;
    player.velocity.y = PLAYER_LONG_JUMP_FORCE;
    player.dir = long_jump_dir;
    player.facing_yaw = YawFromDirection(long_jump_dir);
    player.crouch_jump_window_frames = 0;
    BeginAirborne();
}

// jump away from a wall
static void BeginWallJump(Vector3 jump_dir) {
    jump_dir = NormalizeHorizontalOrZero(jump_dir);
    if (!HasHorizontalDirection(jump_dir)) {
        return;
    }

    player.velocity.x = jump_dir.x * PLAYER_WALL_JUMP_PUSH;
    player.velocity.z = jump_dir.z * PLAYER_WALL_JUMP_PUSH;
    player.velocity.y = PLAYER_WALL_JUMP_UP;
    player.dir = jump_dir;
    player.facing_yaw = YawFromDirection(jump_dir);
    player.ledge_regrab_cooldown_frames = PLAYER_LEDGE_REGRAB_COOLDOWN_FRAMES;
    BeginAirborne();
}

// drop from a ledge
static void BeginLedgeDrop(void) {
    player.velocity.y = PLAYER_LEDGE_DROP_SPEED;
    player.ledge_regrab_cooldown_frames = PLAYER_LEDGE_REGRAB_COOLDOWN_FRAMES;
    BeginAirborne();
}

// start the ledge climb
static void BeginLedgeClimb(void) {
    player.climb_start_position = player.position;
    player.climb_t = 0.0f;
    player.state = PLAYER_STATE_LEDGE_CLIMB;
}

// start a slide
static void EnterSlide(void) {
    Vector3 slide_dir = NormalizeHorizontalOrZero(player.velocity);

    if (!HasHorizontalDirection(slide_dir)) {
        slide_dir = NormalizeHorizontalOrZero(player.dir);
    }
    if (!HasHorizontalDirection(slide_dir)) {
        slide_dir = FacingForward();
    }

    player.velocity.x += slide_dir.x * PLAYER_SLIDE_ENTER_BOOST;
    player.velocity.z += slide_dir.z * PLAYER_SLIDE_ENTER_BOOST;
    player.dir = slide_dir;
    player.facing_yaw = YawFromDirection(slide_dir);
    player.state = PLAYER_STATE_SLIDE;
    player.crouching = true;
    player.running = false;
}

// pick ledge probe dir
static Vector3 GetLedgeProbeForward(Vector3 desired_dir) {
    Vector3 forward = {player.dir.x, 0.0f, player.dir.z};
    float horizontal_speed = sqrtf(player.velocity.x * player.velocity.x + player.velocity.z * player.velocity.z);

    if (Vector3LengthSqr(desired_dir) > 0.0001f) {
        return desired_dir;
    }

    if (Vector3LengthSqr(forward) > 0.0001f) {
        return Vector3Normalize(forward);
    }

    if (horizontal_speed > 0.0001f) {
        return Vector3Normalize((Vector3){player.velocity.x, 0.0f, player.velocity.z});
    }

    return (Vector3){sinf(player.facing_yaw), 0.0f, cosf(player.facing_yaw)};
}

// finish the ledge climb
static void CompleteLedgeClimb(PlayerInput input) {
    Vector3 slide_dir = NormalizeHorizontalOrZero(player.dir);

    player.position = player.ledge_stand_position;
    player.grounded = true;
    player.state = PLAYER_STATE_GROUNDED;

    if (!input.crouch_down) {
        SetGroundedMoveFlags(input);
        return;
    }

    if (!HasHorizontalDirection(slide_dir)) {
        slide_dir = FacingForward();
    }

    player.velocity.x = slide_dir.x * PLAYER_SLIDE_START_SPEED;
    player.velocity.z = slide_dir.z * PLAYER_SLIDE_START_SPEED;
    player.dir = slide_dir;
    player.facing_yaw = YawFromDirection(slide_dir);
    EnterSlide();
}

// try to grab a ledge
static bool TryStartLedgeHang(Vector3 desired_dir) {
    CollisionLedgeGrab ledge_grab;
    Vector3 forward = GetLedgeProbeForward(desired_dir);
    CollisionLedgeDebug ledge_debug = {0};

    if (!CollisionFindLedgeGrab(&world, player.position, player.radius, player.height, forward, &ledge_grab, &ledge_debug)) {
        player.ledge_debug = ledge_debug;
        return false;
    }

    player.ledge_debug = ledge_debug;
    BeginLedgeHang(ledge_grab);
    return true;
}

// run the hang state
static void UpdateLedgeHangState(PlayerFrame *frame) {
    player.position = player.ledge_hang_position;
    player.velocity = (Vector3){0.0f, 0.0f, 0.0f};
    player.grounded = false;

    if (frame->input.crouch_released) {
        BeginLedgeDrop();
        return;
    }

    if (!frame->input.jump_pressed) {
        return;
    }

    float toward_wall = 0.0f;

    if (Vector3LengthSqr(frame->desired_dir) > 0.0001f) {
        toward_wall = Vector3DotProduct(frame->desired_dir, player.dir);
    }

    if (toward_wall < -0.35f) {
        Vector3 jump_dir = Vector3Scale(player.dir, -1.0f);

        player.velocity = Vector3Scale(jump_dir, PLAYER_LEDGE_JUMP_PUSH);
        player.velocity.y = PLAYER_LEDGE_JUMP_UP;
        player.dir = jump_dir;
        player.facing_yaw = YawFromDirection(jump_dir);
        player.ledge_regrab_cooldown_frames = PLAYER_LEDGE_REGRAB_COOLDOWN_FRAMES;
        BeginAirborne();
        return;
    }

    BeginLedgeClimb();
}

// run the climb state
static void UpdateLedgeClimbState(PlayerFrame *frame) {
    (void)frame;
    player.climb_t += PLAYER_FIXED_DT / PLAYER_LEDGE_CLIMB_TIME;
    if (player.climb_t > 1.0f) {
        player.climb_t = 1.0f;
    }

    player.position = Vector3Lerp(player.climb_start_position, player.ledge_stand_position, player.climb_t);

    player.velocity = (Vector3){0.0f, 0.0f, 0.0f};
    player.grounded = false;

    if (player.climb_t >= 1.0f) {
        CompleteLedgeClimb(frame->input);
    }
}

// run the grounded state
static void UpdateGroundedState(PlayerFrame *frame) {
    if (frame->input.crouch_down && !player.crouching) {
        player.crouch_jump_window_frames = PLAYER_LONG_JUMP_WINDOW_FRAMES;
    } else if (player.crouch_jump_window_frames > 0) {
        player.crouch_jump_window_frames -= 1;
    }

    player.ledge_regrab_cooldown_frames = 0;
    SetGroundedMoveFlags(frame->input);

    if (CanStartSlide(frame->input)) {
        EnterSlide();
    }

    if (!frame->input.jump_pressed) {
        return;
    }

    if (player.state == PLAYER_STATE_SLIDE) {
        BeginJump();
        return;
    }

    if (frame->input.crouch_down && player.crouch_jump_window_frames > 0) {
        BeginLongJump(frame->desired_dir);
        frame->long_jump = true;
        return;
    }

    BeginJump();
}

// run the air state
static void UpdateAirborneState(PlayerFrame *frame) {
    (void)frame;
    ClearAirMoveFlags();
    player.velocity.y -= PLAYER_GRAVITY * PLAYER_FIXED_DT;
}

// run the slide state
static void UpdateSlideState(PlayerFrame *frame) {
    if (player.crouch_jump_window_frames > 0) {
        player.crouch_jump_window_frames -= 1;
    }

    player.ledge_regrab_cooldown_frames = 0;
    player.crouching = true;
    player.running = false;

    if (frame->input.jump_pressed && player.grounded) {
        BeginJump();
    }
}

// update flat movement
static void ApplyHorizontalMovement(PlayerFrame *frame) {
    Vector3 horizontal_velocity = {
        player.velocity.x,
        0.0f,
        player.velocity.z,
    };

    if (player.state == PLAYER_STATE_SLIDE && player.grounded) {
        float slide_speed = HorizontalSpeed(horizontal_velocity);
        Vector3 slide_dir =
            slide_speed > 0.0001f ? Vector3Scale(horizontal_velocity, 1.0f / slide_speed) : NormalizeHorizontalOrZero(player.dir);

        if (Vector3LengthSqr(frame->desired_dir) > 0.0001f && Vector3DotProduct(frame->desired_dir, slide_dir) > -0.2f) {
            slide_dir = Vector3Normalize(Vector3Lerp(slide_dir, frame->desired_dir, PLAYER_SLIDE_CONTROL * PLAYER_FIXED_DT));
        }

        slide_speed *= PLAYER_SLIDE_FRICTION;
        horizontal_velocity = Vector3Scale(slide_dir, slide_speed);
        player.dir = slide_dir;
    } else {
        float decel = player.grounded ? PLAYER_GROUND_FRICTION : PLAYER_AIR_DRAG;
        float max_accel = player.grounded ? PLAYER_GROUND_ACCEL : PLAYER_AIR_ACCEL;
        float desired_speed = frame->long_jump ? PLAYER_LONG_JUMP_SPEED : DesiredMoveSpeed(frame->input);
        float horizontal_length;

        player.dir = Vector3Lerp(player.dir, frame->desired_dir, PLAYER_CONTROL * PLAYER_FIXED_DT);
        player.dir.y = 0.0f;

        horizontal_velocity.x *= decel;
        horizontal_velocity.z *= decel;
        horizontal_length = Vector3Length(horizontal_velocity);

        if (horizontal_length < desired_speed * 0.01f) {
            horizontal_velocity = (Vector3){0.0f, 0.0f, 0.0f};
        }

        if (Vector3LengthSqr(player.dir) > 0.0001f) {
            float speed = Vector3DotProduct(horizontal_velocity, player.dir);
            float accel = Clamp(desired_speed - speed, 0.0f, max_accel * PLAYER_FIXED_DT);
            horizontal_velocity.x += player.dir.x * accel;
            horizontal_velocity.z += player.dir.z * accel;
        }
    }

    player.velocity.x = horizontal_velocity.x;
    player.velocity.z = horizontal_velocity.z;
}

// react to collision flags
static void ResolveMoveResult(CollisionMoveResult move_result) {
    if (move_result.hit_x) {
        player.velocity.x = 0.0f;
    }
    if (move_result.hit_z) {
        player.velocity.z = 0.0f;
    }
    if (move_result.grounded) {
        player.velocity.y = 0.0f;
        player.grounded = true;
        if (player.state != PLAYER_STATE_SLIDE) {
            player.state = PLAYER_STATE_GROUNDED;
        }
    } else if (move_result.ceiling && player.velocity.y > 0.0f) {
        player.velocity.y = 0.0f;
    } else {
        player.grounded = false;
        if (player.state == PLAYER_STATE_GROUNDED || player.state == PLAYER_STATE_SLIDE) {
            player.state = PLAYER_STATE_AIRBORNE;
        }
    }
}

// try a wall jump
static void ResolveWallJump(PlayerFrame *frame, CollisionMoveResult move_result) {
    Vector3 jump_dir = {0.0f, 0.0f, 0.0f};

    if (frame->started_grounded || player.grounded || !frame->input.jump_pressed || (!move_result.hit_x && !move_result.hit_z)) {
        return;
    }

    if (move_result.hit_x) {
        float x_sign = frame->attempted_delta.x;
        if (fabsf(x_sign) <= 0.0001f) {
            x_sign = frame->desired_dir.x;
        }
        jump_dir.x = x_sign > 0.0f ? -1.0f : 1.0f;
    }

    if (move_result.hit_z) {
        float z_sign = frame->attempted_delta.z;
        if (fabsf(z_sign) <= 0.0001f) {
            z_sign = frame->desired_dir.z;
        }
        jump_dir.z = z_sign > 0.0f ? -1.0f : 1.0f;
    }

    BeginWallJump(jump_dir);
}

// fix slide state after move
static void ResolveSlideState(PlayerFrame *frame) {
    if (player.state == PLAYER_STATE_SLIDE) {
        if (!player.grounded) {
            player.state = PLAYER_STATE_AIRBORNE;
        } else if (!frame->input.crouch_down || HorizontalSpeed(player.velocity) < PLAYER_SLIDE_END_SPEED) {
            player.state = PLAYER_STATE_GROUNDED;
            SetGroundedMoveFlags(frame->input);
        }
        return;
    }

    if (CanStartSlide(frame->input)) {
        EnterSlide();
    }
}

// snap down to ground
static bool ResolveGroundSnap(PlayerFrame *frame, BoundingBox *bounds) {
    bool should_slide_on_land;

    if (player.grounded || player.velocity.y > 0.0f) {
        return false;
    }
    if (!CollisionSnapBoxToGround(&world, bounds, 0.15f)) {
        return false;
    }

    should_slide_on_land = frame->input.crouch_down && HorizontalSpeed(player.velocity) >= PLAYER_SLIDE_END_SPEED &&
                           (player.state == PLAYER_STATE_SLIDE || HorizontalSpeed(player.velocity) >= PLAYER_SLIDE_START_SPEED);

    SetPlayerBoundsPosition(*bounds);
    if (should_slide_on_land) {
        player.velocity.y = 0.0f;
        player.grounded = true;
        player.state = PLAYER_STATE_SLIDE;
        player.crouching = true;
        player.running = false;
        return true;
    }

    player.velocity.y = 0.0f;
    player.grounded = true;
    player.state = PLAYER_STATE_GROUNDED;
    SetGroundedMoveFlags(frame->input);
    return true;
}

// handle post move state changes
static bool HandlePostMoveTransitions(PlayerFrame *frame, BoundingBox *bounds, CollisionMoveResult move_result) {
    ResolveWallJump(frame, move_result);
    ResolveSlideState(frame);

    if (!player.grounded && player.velocity.y <= 0.0f && player.ledge_regrab_cooldown_frames <= 0) {
        if (TryStartLedgeHang(frame->desired_dir)) {
            return true;
        }
    }

    *bounds = PlayerBounds();
    ResolveGroundSnap(frame, bounds);
    return false;
}

// public

// reset the player
void PlayerInit(void) {
    player.position = (Vector3){0.0f, 0.01f, 0.0f};
    player.velocity = (Vector3){0.0f, 0.0f, 0.0f};
    player.dir = (Vector3){0.0f, 0.0f, 1.0f};
    player.ledge_hang_position = (Vector3){0.0f, 0.0f, 0.0f};
    player.ledge_stand_position = (Vector3){0.0f, 0.0f, 0.0f};
    player.climb_start_position = (Vector3){0.0f, 0.0f, 0.0f};
    player.ledge_debug = (CollisionLedgeDebug){0};
    player.radius = PLAYER_RADIUS;
    player.height = PLAYER_HEIGHT;
    player.facing_yaw = 0.0f;
    player.climb_t = 0.0f;
    player.crouch_jump_window_frames = 0;
    player.ledge_regrab_cooldown_frames = 0;
    player.grounded = true;
    player.running = false;
    player.crouching = false;
    player.state = PLAYER_STATE_GROUNDED;
}

// run one player step
void PlayerUpdate(void) {
    BoundingBox bounds = PlayerBounds();
    PlayerFrame frame = {
        .input = ReadPlayerInput(),
        .desired_dir = {0.0f, 0.0f, 0.0f},
        .attempted_delta = {0.0f, 0.0f, 0.0f},
        .started_grounded = player.grounded,
        .long_jump = false,
    };
    CollisionMoveResult move_result = {0};

    frame.desired_dir = MakeMoveDirection(frame.input.move_mask);

    if (player.state == PLAYER_STATE_LEDGE_HANG) {
        UpdateLedgeHangState(&frame);
        return;
    }
    if (player.state == PLAYER_STATE_LEDGE_CLIMB) {
        UpdateLedgeClimbState(&frame);
        return;
    }

    if (player.ledge_regrab_cooldown_frames > 0) {
        player.ledge_regrab_cooldown_frames -= 1;
    }

    switch (player.state) {
    case PLAYER_STATE_GROUNDED:
        UpdateGroundedState(&frame);
        break;
    case PLAYER_STATE_AIRBORNE:
        UpdateAirborneState(&frame);
        break;
    case PLAYER_STATE_SLIDE:
        UpdateSlideState(&frame);
        break;
    case PLAYER_STATE_LEDGE_HANG:
    case PLAYER_STATE_LEDGE_CLIMB:
        return;
    }

    ApplyHorizontalMovement(&frame);
    UpdateFacing();

    frame.attempted_delta = Vector3Scale(player.velocity, PLAYER_FIXED_DT);
    bounds = CollisionMoveBox(&world, PlayerBounds(), frame.attempted_delta, &move_result);
    SetPlayerBoundsPosition(bounds);
    ResolveMoveResult(move_result);

    if (HandlePostMoveTransitions(&frame, &bounds, move_result)) {
        return;
    }
}
