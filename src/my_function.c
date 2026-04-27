#include <stdio.h>
#include <stdlib.h>
#include "my_function.h"

void my_function() {
    printf("Hello from my_function!\n");
}

void initialize_world(World* world) {
    // 初始化沙盒参数
    world->x = 100.0;  // 沙盒长度
    world->y = 100.0;  // 沙盒宽度

    world->time_step = 0.01;  // 时间步长
    world->time_total = 10.0; // 总模拟时间
    world->time_current = 0.0; // 当前模拟时间
    world->time_step_max = 0.1; // 最大时间步长

    world->ball_e = 1.0; // 球碰撞后的恢复系数
    world->wall_e = 1.0; // 墙碰撞后的恢复系数
    world->drag_coefficient = 0.1;  // 空气阻力系数
    world->gravity = 9.81;  // 重力加速度

    world->num_ball = 10;  // 球的数量
    world->ball_max_radius = 5.0;  // 球的最大半径
    world->ball_min_radius = 1.0;  // 球的最小半径
}

//小球初始化子函数
void initialize_ball_sub(Ball* ball, int id, double x, double y, double radius, double mass) {
    ball->id = id;
    ball->x = x;
    ball->y = y;
    ball->vx = 0.0;
    ball->vy = 0.0;
    ball->radius = radius;
    ball->mass = mass; // 假设所有球的质量相同
}
//

Ball* initialize_balls(World* world) {
    Ball* balls = malloc(world->num_ball * sizeof(Ball));
    if (!balls) return NULL;
    // 根据world->num_ball的数量初始化球
    for (int i = 0; i < world->num_ball; i++) {
        double radius = world->ball_min_radius + (world->ball_max_radius - world->ball_min_radius) * (rand() / (double)RAND_MAX);
        double mass = radius * radius * radius; // 假设质量与体积成正比
        double x = radius + (world->x - 2 * radius) * (rand() / (double)RAND_MAX); // 确保球完全在沙盒内
        double y = radius + (world->y - 2 * radius) * (rand() / (double)RAND_MAX);
        initialize_ball_sub(&balls[i], i, x, y, radius, mass);
    }
    // free(balls);
    return balls;
}

void test_world() {
    World world;
    initialize_world(&world);

    Ball* balls = initialize_balls(&world);
    printf("World initialized with %d balls.\n", world.num_ball);
    // 这里可以添加更多的测试代码，例如打印球的信息等
    // 打印小球的x,y坐标和半径
    for (int i = 0; i < world.num_ball; i++) {
        printf("Ball %d: x=%.2f, y=%.2f, radius=%.2f\n", balls[i].id, balls[i].x, balls[i].y, balls[i].radius);
    }
    free(balls); // 记得释放分配的内存
}