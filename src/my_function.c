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

    world->time_step = 0.001;  // 时间步长
    world->time_total = 10.0; // 总模拟时间
    world->time_current = 0.0; // 当前模拟时间
    world->time_step_max = 0.1; // 最大时间步长

    world->ball_e = 1.0; // 球碰撞后的恢复系数
    world->wall_e = 1.0; // 墙碰撞后的恢复系数
    world->wall_coefficient = 0.001;  // 墙的摩擦力恢复系数
    world->drag_coefficient = 0.1;  // 空气阻力系数
    world->gravity = 9.81;  // 重力加速度

    world->num_ball = 100;  // 球的数量
    world->ball_max_radius = 1.9;  // 球的最大半径
    world->ball_min_radius = 0.5;  // 球的最小半径


    world->m = 5.0; // 每个分区的大小为10x10，要求大于球的最大直径，即2*ball_max_radius=10.0
    world->num_partition_x = (int)(world->x / world->m);
    world->num_partition_y = (int)(world->y / world->m);
}

//小球初始化子函数
void initialize_ball_sub(World* world, Ball* ball, int id, double x, double y, double radius, double mass) {
    ball->id = id;
    ball->x = x;
    ball->y = y;
    ball->vx = 0.0;
    ball->vy = 0.0;
    ball->radius = radius;
    ball->mass = mass; 

    ball->color = 0xFF0000; // 默认颜色为红色
    // 根据球的位置计算它所在的分区索引
    ball->partition_x = (int)(ball->x / world->m);
    ball->partition_y = (int)(ball->y / world->m);
    // 根据球的最大速度和时间步长计算速度比较的最小值，避免长时间的微小速度导致的性能问题
    ball->vx_max = 100.0; // 可以根据需要调整最大速度
    ball->vy_max = 100.0; // 可以根据需要调整最大速度
    ball->vx_min_compare = 0.0001; // 降低阈值，允许小速度存在
    ball->vy_min_compare = 0.0001; // 降低阈值，允许小速度存在
}
//

Ball* initialize_balls(World* world) {
    Ball* balls = malloc(world->num_ball * sizeof(Ball));
    if (!balls) return NULL;
    // 根据world->num_ball的数量初始化球
    //小球产生方式1 随机生成球的位置、半径和质量，确保它们在沙盒内且不重叠
    for (int i = 0; i < world->num_ball; i++) {
        double radius = world->ball_min_radius + (world->ball_max_radius - world->ball_min_radius) * (rand() / (double)RAND_MAX);
        double mass = radius * radius; // 假设质量与面积成正比
        double x = radius + (world->x - 2 * radius) * (rand() / (double)RAND_MAX); // 确保球完全在沙盒内
        double y = radius + (world->y - 2 * radius) * (rand() / (double)RAND_MAX);
        
        // 检查新球是否与现有球重叠
        while (check_overlap(balls, i, x, y, radius)) {
            x = radius + (world->x - 2 * radius) * (rand() / (double)RAND_MAX);
            y = radius + (world->y - 2 * radius) * (rand() / (double)RAND_MAX);
        }

        initialize_ball_sub(world, &balls[i], i, x, y, radius, mass);
    }
    // free(balls);
    return balls;
}

// 检查新球是否与现有球重叠
bool check_overlap(Ball* balls, int num_balls, double x, double y, double radius) {
    // 遍历现有球，检查是否与新球重叠,复杂度为O(n)，如果球的数量较多，可能需要优化，例如使用空间划分等方法来减少检查的数量
    for (int i = 0; i < num_balls; i++) {
        double dx = balls[i].x - x;
        double dy = balls[i].y - y;
        double distance = sqrt(dx * dx + dy * dy);
        if (distance < balls[i].radius + radius) {
            return true; // 有重叠
        }
    }
    return false; // 没有重叠
}

// 小球更新函数 - 改进版：支持力系统 + 力传递
void status_update(World* world, Ball* balls) {
    // 步骤1: 计算物理力并更新速度（不包括碰撞力）
    for (int i = 0; i < world->num_ball; i++) {
        // 应用重力力（始终应用）
        balls[i].vy -= world->gravity * world->time_step;

        // 计算空气阻力（如果有速度）
        double speed = sqrt(balls[i].vx * balls[i].vx + balls[i].vy * balls[i].vy);
        if (speed > 0.0) {
            if (speed > sqrt(world->time_step_max * world->gravity / world->drag_coefficient)) {
                double drag_force = world->drag_coefficient * speed * speed;
                double drag_acceleration_x = -drag_force * balls[i].vx / speed / balls[i].mass;
                double drag_acceleration_y = -drag_force * balls[i].vy / speed / balls[i].mass;
                balls[i].vx += drag_acceleration_x * world->time_step;
                balls[i].vy += drag_acceleration_y * world->time_step;
            } else {
                double drag_acceleration_x = -world->drag_coefficient * balls[i].vx / balls[i].mass;
                double drag_acceleration_y = -world->drag_coefficient * balls[i].vy / balls[i].mass;
                balls[i].vx += drag_acceleration_x * world->time_step;
                balls[i].vy += drag_acceleration_y * world->time_step;
            }
        }

        // 速度阈值处理
        if (fabs(balls[i].vx) < balls[i].vx_min_compare) balls[i].vx = 0.0;
        if (fabs(balls[i].vy) < balls[i].vy_min_compare) balls[i].vy = 0.0;

        // 速度上限
        if (balls[i].vx > balls[i].vx_max) balls[i].vx = balls[i].vx_max;
        else if (balls[i].vx < -balls[i].vx_max) balls[i].vx = -balls[i].vx_max;
        if (balls[i].vy > balls[i].vy_max) balls[i].vy = balls[i].vy_max;
        else if (balls[i].vy < -balls[i].vy_max) balls[i].vy = -balls[i].vy_max;
    }

    // 步骤2: 碰撞检测和冲量响应
    for (int i = 0; i < world->num_ball; i++) {
        // 墙壁碰撞 - 改进版：只处理明显穿透的情况，并应用墙面摩擦力
        double wall_threshold = 0.001;  // 小阈值避免过度修正

        // 左墙碰撞
        if (balls[i].x - balls[i].radius <= 0) {
            if (balls[i].vx < 0) {  // 只在向左运动时反弹
                balls[i].vx = -world->wall_e * balls[i].vx;
            }
            // 应用墙面摩擦力：减小平行于墙面的速度分量（vy）
            //balls[i].vy *= (1.0 - world->wall_coefficient);
            balls[i].x = fmax(balls[i].x, balls[i].radius + wall_threshold);
        } 
        // 右墙碰撞
        else if (balls[i].x + balls[i].radius >= world->x) {
            if (balls[i].vx > 0) {  // 只在向右运动时反弹
                balls[i].vx = -world->wall_e * balls[i].vx;
            }
            // 应用墙面摩擦力：减小平行于墙面的速度分量（vy）
            //balls[i].vy *= (1.0 - world->wall_coefficient);
            balls[i].x = fmin(balls[i].x, world->x - balls[i].radius - wall_threshold);
        }

        // 下墙碰撞（地面）
        if (balls[i].y - balls[i].radius <= 0) {
            if (balls[i].vy < 0) {  // 只在向下运动时反弹
                balls[i].vy = -world->wall_e * balls[i].vy;
            }
            // 应用墙面摩擦力：减小平行于墙面的速度分量（vx）
            //balls[i].vx *= (1.0 - world->wall_coefficient);
            balls[i].y = fmax(balls[i].y, balls[i].radius + wall_threshold);
        } 
        // 上墙碰撞（天花板）
        else if (balls[i].y + balls[i].radius >= world->y) {
            if (balls[i].vy > 0) {  // 只在向上运动时反弹
                balls[i].vy = -world->wall_e * balls[i].vy;
            }
            // 应用墙面摩擦力：减小平行于墙面的速度分量（vx）
            // balls[i].vx *= (1.0 - world->wall_coefficient);
            balls[i].y = fmin(balls[i].y, world->y - balls[i].radius - wall_threshold);
        }

        // 球间碰撞
        for (int j = i + 1; j < world->num_ball; j++) {
            if (balls[j].partition_x < balls[i].partition_x - 1 || balls[j].partition_x > balls[i].partition_x + 1 ||
                balls[j].partition_y < balls[i].partition_y - 1 || balls[j].partition_y > balls[i].partition_y + 1) {
                continue;
            }

            double dx = balls[j].x - balls[i].x;
            double dy = balls[j].y - balls[i].y;
            double distance = sqrt(dx * dx + dy * dy);
            double min_distance = balls[i].radius + balls[j].radius;

            if (distance < min_distance) {
                // 分离位置
                double overlap = 0.5 * (min_distance - distance);
                double normal_x = dx / distance;
                double normal_y = dy / distance;

                balls[i].x -= overlap * normal_x;
                balls[i].y -= overlap * normal_y;
                balls[j].x += overlap * normal_x;
                balls[j].y += overlap * normal_y;

                // 冲量响应
                double relative_velocity_x = balls[i].vx - balls[j].vx;  
                double relative_velocity_y = balls[i].vy - balls[j].vy;
                double velocity_along_normal = relative_velocity_x * normal_x + relative_velocity_y * normal_y;

                if (velocity_along_normal < 0) {
                    double restitution = world->ball_e;
                    double impulse_scalar = -(1 + restitution) * velocity_along_normal / (1 / balls[i].mass + 1 / balls[j].mass);
                    double impulse_x = impulse_scalar * normal_x;
                    double impulse_y = impulse_scalar * normal_y;

                    balls[i].vx += impulse_x / balls[i].mass;
                    balls[i].vy += impulse_y / balls[i].mass;
                    balls[j].vx -= impulse_x / balls[j].mass;
                    balls[j].vy -= impulse_y / balls[j].mass;
                }
            }
        }
    }

    // 步骤3: 支持力系统 - 只处理地面接触
    // 简化版：只在球接触地面且几乎静止时提供微弱支持力
    // for (int i = 0; i < world->num_ball; i++) {
    //     // 地面支持力：只在球接触地面且几乎静止时才应用
    //     double ground_penetration = balls[i].radius - balls[i].y;
    //     if (ground_penetration > 0.001 && fabs(balls[i].vy) < 0.01) {  // 轻微接触且几乎静止
    //         double support_force = 0.02 * balls[i].mass * world->gravity;  // 很弱的支持力
    //         balls[i].vy += (support_force / balls[i].mass) * world->time_step;
    //         // 不强制修正位置，让物理自然处理
    //     }
    // }

    // 步骤4: 更新位置
    for (int i = 0; i < world->num_ball; i++) {
        balls[i].x += balls[i].vx * world->time_step;
        balls[i].y += balls[i].vy * world->time_step;

        // 更新分区索引
        balls[i].partition_x = (int)(balls[i].x / world->m);
        balls[i].partition_y = (int)(balls[i].y / world->m);
    }

    // 更新世界时间
    world->time_current += world->time_step;
}

void test_world() {
    World world;
    initialize_world(&world);

    Ball* balls = initialize_balls(&world);
    printf("World initialized with %d balls.\n", world.num_ball);
    // 这里可以添加更多的测试代码，例如打印球的信息等
    // 打印小球的和x,y坐标半径,速度等信息，验证它们的正确性，测试小球状态更新函数，调用status_update函数，并打印更新后的小球信息，验证它们的正确性
    //时间步进10次，每次调用status_update函数，并打印更新后的小球信息，验证它们的正确性

    for (int i = 0; i < 10000; i++) {        
        for (int j = 0; j < world.num_ball; j++) {
            printf("Ball %d: x=%.2f, y=%.2f, radius=%.2f, vx=%.2f, vy=%.2f\n", balls[j].id, balls[j].x, balls[j].y, balls[j].radius, balls[j].vx, balls[j].vy);
        }
        status_update(&world, balls);
    }
    free(balls); // 记得释放分配的内存
}
