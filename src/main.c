#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "my_function.h"

/**
 * @brief 线程安全的数据共享结构体
 *
 * 用于在主线程（渲染）和物理计算线程之间安全地共享小球状态数据。
 * 使用互斥锁保护共享数据，避免多线程同时读写导致的数据竞争。
 */
typedef struct {
    World* world;       /**< 物理世界指针 */
    Ball* balls;        /**< 小球数组指针 */
    SDL_mutex* mutex;   /**< 互斥锁，保护balls数据的并发访问 */
    volatile int quit;  /**< 退出标志，volatile确保多线程间可见性 */
} SharedData;

/**
 * @brief 在渲染器上绘制一个实心圆
 *
 * 使用水平扫描线算法，通过逐行绘制水平线段来填充圆形区域。
 * 对于每一行（dy），计算该行上圆的水平半宽（dx），
 * 然后从 (cx - dx) 到 (cx + dx) 绘制一条水平线。
 *
 * @param renderer SDL渲染器指针
 * @param cx       圆心x坐标（屏幕坐标）
 * @param cy       圆心y坐标（屏幕坐标）
 * @param radius   圆的半径（像素）
 */
static void draw_filled_circle(SDL_Renderer* renderer, int cx, int cy, int radius) {
    for (int dy = -radius; dy <= radius; dy++) {
        int dx = (int)sqrt((double)(radius * radius - dy * dy));
        SDL_RenderDrawLine(renderer, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}

/**
 * @brief 将世界坐标系中的坐标转换为屏幕坐标系中的坐标
 *
 * 世界坐标系：原点在左下角，x向右为正，y向上为正。
 * 屏幕坐标系：原点在左上角，x向右为正，y向下为正。
 * 该函数同时应用缩放和平移（翻转y轴）转换。
 *
 * @param world   世界对象指针，用于获取世界高度（world->y）
 * @param x       世界坐标系中的x坐标
 * @param y       世界坐标系中的y坐标
 * @param sx      输出参数，转换后的屏幕x坐标
 * @param sy      输出参数，转换后的屏幕y坐标
 * @param scale_x x方向的缩放比例（像素/世界单位）
 * @param scale_y y方向的缩放比例（像素/世界单位）
 */
static void world_to_screen(const World* world, double x, double y, int* sx, int* sy, double scale_x, double scale_y) {
    *sx = (int)(x * scale_x);
    *sy = (int)(world->y * scale_y - y * scale_y);
}

/**
 * @brief 物理计算线程函数（运行在独立线程中）
 *
 * 在独立的线程中持续运行，使用固定时间步长更新物理状态。
 * 通过记录时间增量，累积到 accumulator 中，然后以固定时间步长
 * 多次调用 status_update()，确保物理模拟的稳定性和精确性。
 * 每次更新前锁定互斥锁，更新后立即释放，让渲染线程能够读取最新数据。
 *
 * @param data 指向SharedData结构体的指针
 * @return int 线程退出码
 */
static int physics_thread_func(void* data) {
    SharedData* shared = (SharedData*)data;
    const double fixed_dt = shared->world->time_step;
    Uint32 previous_ticks = SDL_GetTicks();
    double accumulator = 0.0;

    while (!shared->quit) {
        // 计算自上次更新以来的时间增量（秒）
        Uint32 current_ticks = SDL_GetTicks();
        double frame_seconds = (current_ticks - previous_ticks) / 1000.0;
        previous_ticks = current_ticks;

        // 限制最大帧时间，防止长时间暂停后出现"时间爆炸"
        if (frame_seconds > 0.05) {
            frame_seconds = 0.05;
        }
        accumulator += frame_seconds;

        // 锁定互斥锁，以固定时间步长多次更新物理状态
        SDL_LockMutex(shared->mutex);
        while (accumulator >= fixed_dt) {
            status_update(shared->world, shared->balls);
            accumulator -= fixed_dt;
        }
        SDL_UnlockMutex(shared->mutex);

        // 如果物理计算比实时快，稍微等待一下，避免忙等占用过多CPU
        // 但如果物理计算已经落后，则不等待，尽快追赶
        if (accumulator < fixed_dt) {
            SDL_Delay(1);
        }
    }

    return 0;
}

/**
 * @brief 主函数 - 重力沙箱模拟程序入口（多线程版本）
 *
 * 程序流程：
 * 1. 初始化SDL视频子系统
 * 2. 初始化物理世界和所有小球
 * 3. 创建窗口和渲染器
 * 4. 创建物理计算线程（独立线程以固定时间步长更新物理状态，利用多核CPU）
 * 5. 进入主渲染循环（主线程）：
 *    a. 处理事件（如关闭窗口）
 *    b. 锁定互斥锁，读取最新小球状态
 *    c. 清空屏幕并绘制所有小球
 *    d. 释放互斥锁
 *    e. 限制帧率约为60 FPS
 * 6. 等待物理线程退出，释放资源
 *
 * 多线程设计说明：
 * - 物理计算线程：持续运行，使用固定时间步长（fixed_dt）多次调用status_update()
 * - 渲染线程（主线程）：以约60FPS的速率读取最新状态并绘制到屏幕
 * - 互斥锁：保护balls数组，防止两个线程同时读写造成数据竞争
 * - 优势：物理计算和渲染分别在独立线程中运行，多核CPU上可并行执行
 *
 * @param argc 命令行参数个数
 * @param argv 命令行参数数组
 * @return int 程序退出码（0表示成功，非0表示出错）
 */
int main(int argc, char* argv[]) {
    // 初始化SDL视频子系统
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
        return 1;
    }

    // 初始化物理世界
    World world;
    initialize_world(&world);

    // 初始化所有小球
    Ball* balls = initialize_balls(&world);
    if (!balls) {
        fprintf(stderr, "failed to allocate balls\n");
        SDL_Quit();
        return 1;
    }

    printf("World initialized with %d balls.\n", world.num_ball);

    // 创建SDL窗口
    const int window_width = 800;
    const int window_height = 600;
    SDL_Window* window = SDL_CreateWindow("Gravity Sandbox",
                                          SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED,
                                          window_width,
                                          window_height,
                                          SDL_WINDOW_SHOWN);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
        free(balls);
        SDL_Quit();
        return 1;
    }

    // 创建SDL渲染器（启用硬件加速和垂直同步）
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        free(balls);
        SDL_Quit();
        return 1;
    }

    // 计算世界坐标到屏幕坐标的缩放比例
    const double scale_x = window_width / world.x;
    const double scale_y = window_height / world.y;

    // ---- 创建互斥锁和物理计算线程 ----
    // 初始化共享数据
    SharedData shared_data;
    shared_data.world = &world;
    shared_data.balls = balls;
    shared_data.mutex = SDL_CreateMutex();
    shared_data.quit = 0;

    if (!shared_data.mutex) {
        fprintf(stderr, "SDL_CreateMutex Error: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        free(balls);
        SDL_Quit();
        return 1;
    }

    // 创建物理计算线程
    // 物理线程以固定时间步长持续更新小球状态（运行在另一个CPU核心上）
    // 渲染线程以约60FPS的速率读取最新状态并绘制
    SDL_Thread* physics_thread = SDL_CreateThread(physics_thread_func, "PhysicsThread", &shared_data);
    if (!physics_thread) {
        fprintf(stderr, "SDL_CreateThread Error: %s\n", SDL_GetError());
        SDL_DestroyMutex(shared_data.mutex);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        free(balls);
        SDL_Quit();
        return 1;
    }

    int quit = 0;  // 退出标志

    // 主渲染循环（运行在主线程）
    while (!quit) {
        // ---- 事件处理 ----
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                quit = 1;
            }
        }

        // ---- 锁定互斥锁，安全读取小球状态用于渲染 ----
        // 物理线程此时如果正在更新，会等待我们释放锁
        SDL_LockMutex(shared_data.mutex);

        // 清空屏幕为深灰色背景
        SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
        SDL_RenderClear(renderer);

        // 绘制白色边框
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_Rect border = {0, 0, window_width, window_height};
        SDL_RenderDrawRect(renderer, &border);

        // 绘制所有小球
        for (int i = 0; i < world.num_ball; i++) {
            int screen_x, screen_y;
            world_to_screen(&world, balls[i].x, balls[i].y, &screen_x, &screen_y, scale_x, scale_y);
            int radius = (int)(balls[i].radius * fmin(scale_x, scale_y));
            SDL_SetRenderDrawColor(renderer, 255, 100, 100, 255);
            draw_filled_circle(renderer, screen_x, screen_y, radius);
        }

        // 将渲染内容呈现到屏幕上
        SDL_RenderPresent(renderer);

        // ---- 释放互斥锁，允许物理线程继续更新 ----
        SDL_UnlockMutex(shared_data.mutex);

        // ---- 帧率控制 ----
        // 限制帧率约为60 FPS（每帧至少16ms）
        SDL_Delay(16);
    }

    // ---- 通知物理线程退出并等待其结束 ----
    shared_data.quit = 1;
    SDL_WaitThread(physics_thread, NULL);

    // ---- 资源清理 ----
    SDL_DestroyMutex(shared_data.mutex);
    free(balls);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
