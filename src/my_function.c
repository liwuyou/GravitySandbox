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
    world->wall_e = 0.8; // 墙碰撞后的恢复系数
    world->drag_coefficient = 0.1;  // 空气阻力系数
    world->gravity = 9.81;  // 重力加速度

    world->num_ball = 10;  // 球的数量
    world->ball_max_radius = 4.99;  // 球的最大半径
    world->ball_min_radius = 1.0;  // 球的最小半径


    world->m = 10.0; // 每个分区的大小为10x10，要求大于球的最大直径，即2*ball_max_radius=10.0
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
    ball->vx_min_compare = 0.001; // 当速度绝对值小于这个值时，设置为0
    ball->vy_min_compare = 0.001; // 当速度绝对值小于这个值时，设置为0
}
//

Ball* initialize_balls(World* world) {
    Ball* balls = malloc(world->num_ball * sizeof(Ball));
    if (!balls) return NULL;
    // 根据world->num_ball的数量初始化球
    //小球产生方式1 随机生成球的位置、半径和质量，确保它们在沙盒内且不重叠
    for (int i = 0; i < world->num_ball; i++) {
        double radius = world->ball_min_radius + (world->ball_max_radius - world->ball_min_radius) * (rand() / (double)RAND_MAX);
        double mass = radius * radius * radius; // 假设质量与体积成正比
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

// 小球更新函数
void status_update(World* world, Ball* balls) {
    // 这里可以添加小球状态更新的代码，例如根据物理规律更新小球的位置和速度等
    // 判断是否与墙壁碰撞，更新速度和位置，检测x分区0和num_partition_x-1和num_partition_x，y分区0和num_partition_y-1和num_partition_y的边界碰撞
    // // 判断小球之间是否碰撞，更新速度和位置，检测相邻分区的球之间的碰撞,分区内球的碰撞
    for (int i = 0; i < world->num_ball; i++) {
        // 检查与墙壁的碰撞,如果碰撞了，根据墙碰撞后的恢复系数更新速度，并调整位置以确保球不会穿过墙壁
        if(balls[i].partition_x <= 0 || balls[i].partition_x >= world->num_partition_x - 1 || balls[i].partition_y <= 0 || balls[i].partition_y >= world->num_partition_y - 1) {
                    
            if (balls[i].x - balls[i].radius <= 0 || balls[i].x + balls[i].radius >= world->x) { // x+R>=world->x和x-R<=0都表示碰撞了
                balls[i].vx = -world->wall_e * balls[i].vx;   // 根据墙碰撞后的恢复系数更新x方向上的速度
                balls[i].x = (balls[i].x - balls[i].radius <= 0) ? balls[i].radius : world->x - balls[i].radius; // 确保球不会穿过墙壁，调整位置到边界处
            }
            if (balls[i].y - balls[i].radius <= 0 || balls[i].y + balls[i].radius >= world->y) {
                balls[i].vy = -world->wall_e * balls[i].vy;
                balls[i].y = (balls[i].y - balls[i].radius <= 0) ? balls[i].radius : world->y - balls[i].radius;
            }
        }

        // 检测球间碰撞，记录碰撞对，防止两球重复计算，
        for (int j = i + 1; j < world->num_ball; j++) {
            if (balls[j].partition_x < balls[i].partition_x - 1 || balls[j].partition_x > balls[i].partition_x + 1 ||
                balls[j].partition_y < balls[i].partition_y - 1 || balls[j].partition_y > balls[i].partition_y + 1) {
                continue; // 如果球j不在球i所在分区的相邻分区内，则跳过碰撞检测
            }
            double dx = balls[j].x - balls[i].x;
            double dy = balls[j].y - balls[i].y;
            double distance = sqrt(dx * dx + dy * dy);
            if (distance < balls[i].radius + balls[j].radius) {
                // 这里可以添加碰撞处理的代码，例如根据球碰撞后的恢复系数更新速度，并调整位置以确保球不会重叠
                // 弹性碰撞参考平面碰撞，分为切线与法线方向，首先计算法线方向上的相对速度，如果相对速度在法线方向上是分开的，则不处理碰撞，否则根据恢复系数计算冲量，并更新两球的速度，最后调整位置以确保球不会重叠
                double normal_x = dx / distance;  // 法线方向的单位向量
                double normal_y = dy / distance;  // 法线方向的单位向量
                double relative_velocity_x = balls[i].vx - balls[j].vx;  // 计算两球在x方向上的相对速度
                double relative_velocity_y = balls[i].vy - balls[j].vy;  // 计算两球在y方向上的相对速度
                double velocity_along_normal = relative_velocity_x * normal_x + relative_velocity_y * normal_y; // 计算相对速度在法线方向上的分量

                if (velocity_along_normal > 0) continue; // 球正在分开，不需要处理

                double restitution = world->ball_e; // 球碰撞后的恢复系数
                double impulse_scalar = -(1 + restitution) * velocity_along_normal / (1 / balls[i].mass + 1 / balls[j].mass); // 计算冲量标量
                double impulse_x = impulse_scalar * normal_x;  // 计算冲量在x方向上的分量
                double impulse_y = impulse_scalar * normal_y;  // 计算冲量在y方向上的分量

                // 更新球i和球j的速度
                balls[i].vx += impulse_x / balls[i].mass;
                balls[i].vy += impulse_y / balls[i].mass;
                balls[j].vx -= impulse_x / balls[j].mass;
                balls[j].vy -= impulse_y / balls[j].mass;

                // 调整位置以确保球不会重叠
                double overlap = 0.5 * (balls[i].radius + balls[j].radius - distance); // 计算重叠距离的一半
                balls[i].x -= overlap * normal_x;
                balls[i].y -= overlap * normal_y;
                balls[j].x += overlap * normal_x;
                balls[j].y += overlap * normal_y;
            }
        }

        // 根据当前速度更新位置
        balls[i].x += balls[i].vx * world->time_step;
        balls[i].y += balls[i].vy * world->time_step;

        //如果速度过小，可能会导致球长时间处于微小移动状态，增加性能负担，因此当速度绝对值小于某个阈值时，将其设置为0
        if (fabs(balls[i].vx) < balls[i].vx_min_compare) {
            balls[i].vx = 0.0;
        }
        if (fabs(balls[i].vy) < balls[i].vy_min_compare) {
            balls[i].vy = 0.0;
        }
        //设置速度上限，避免速度过大导致的性能问题，可以注释掉这部分代码，如果不需要速度上限
        if (balls[i].vx > balls[i].vx_max) {
            balls[i].vx = balls[i].vx_max;
        }
        else if (balls[i].vx < -balls[i].vx_max) {
            balls[i].vx = -balls[i].vx_max;
        }
        if (balls[i].vy > balls[i].vy_max) {
            balls[i].vy = balls[i].vy_max;
        }
        else if (balls[i].vy < -balls[i].vy_max) {
            balls[i].vy = -balls[i].vy_max;
        }

        // 根据当前加速度更新速度，这里假设只有重力加速度和空气阻力，重力加速度在y方向上，空气阻力与速度成反比
        double speed = sqrt(balls[i].vx * balls[i].vx + balls[i].vy * balls[i].vy);
        if (speed > 0.0) {  // 只有当速度不为零时才计算空气阻力
            if (speed > sqrt(world->time_step_max * world->gravity / world->drag_coefficient)) {
                double drag_force = world->drag_coefficient * speed * speed; // 计算空气阻力的大小
                double drag_acceleration_x = -drag_force * balls[i].vx / speed / balls[i].mass; // 计算空气阻力在x方向上的加速度（阻力方向与速度相反）
                double drag_acceleration_y = -drag_force * balls[i].vy / speed / balls[i].mass; // 计算空气阻力在y方向上的加速度（阻力方向与速度相反）
                balls[i].vx += drag_acceleration_x * world->time_step; // 更新x方向上的速度
                balls[i].vy += (drag_acceleration_y - world->gravity) * world->time_step; // 更新y方向上的速度（重力向下）
            }
            else {
                // 低速情况下的阻力计算，阻力与速度成正比
                double drag_acceleration_x = -world->drag_coefficient * balls[i].vx / balls[i].mass;
                double drag_acceleration_y = -world->drag_coefficient * balls[i].vy / balls[i].mass;
                balls[i].vx += drag_acceleration_x * world->time_step;
                balls[i].vy += (drag_acceleration_y - world->gravity) * world->time_step;
            }
        } else {
            // 速度为零时，只受重力影响
            balls[i].vy -= world->gravity * world->time_step;
        }
        // 更新球所在的分区索引
        balls[i].partition_x = (int)(balls[i].x / world->m);
        balls[i].partition_y = (int)(balls[i].y / world->m);
        // 更新时间
        world->time_current += world->time_step;
    }
    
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