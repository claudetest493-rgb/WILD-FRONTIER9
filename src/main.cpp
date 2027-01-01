#include <SDL.h>
#include <SDL_opengl.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <utility>

namespace {
constexpr int kStartWidth = 1280;
constexpr int kStartHeight = 720;
constexpr float kPi = 3.1415926535F;
constexpr float kMoveSpeed = 8.0F;

struct Camera {
    float x = 0.0F;
    float y = 2.0F;
    float z = 15.0F;
    float yaw = 0.0F;
    float pitch = 0.0F;
};

struct Campfire { float x; float z; float age = 0.0F; };
struct WoodenWall { float x; float z; float yaw; };

struct Survival {
    float health = 100.0F;
    float hunger = 100.0F;
    float thirst = 100.0F;
    float stamina = 100.0F;
    float elapsed = 0.0F;
    int wood = 0;
    int stone = 0;
    int campfires = 0;
    int berries = 0;
    std::vector<Campfire> fireSites;
    std::vector<WoodenWall> woodenWalls;
};

float distanceXZ(float ax, float az, float bx, float bz) {
    const float dx = ax - bx;
    const float dz = az - bz;
    return std::sqrt(dx * dx + dz * dz);
}

enum class Season { Spring, Summer, Autumn, Winter };


void setPerspective(float fov, float aspect, float nearClip, float farClip) {
    const float top = nearClip * std::tan(fov * kPi / 360.0F);
    const float right = top * aspect;
    glFrustum(-right, right, -top, top, nearClip, farClip);
}

void color(float r, float g, float b) { glColor3f(r, g, b); }

void box(float x, float y, float z, float sx, float sy, float sz) {
    const float x0=x-sx*0.5F, x1=x+sx*0.5F;
    const float y0=y, y1=y+sy;
    const float z0=z-sz*0.5F, z1=z+sz*0.5F;
    glBegin(GL_QUADS);
    glVertex3f(x0,y0,z1); glVertex3f(x1,y0,z1); glVertex3f(x1,y1,z1); glVertex3f(x0,y1,z1);
    glVertex3f(x1,y0,z0); glVertex3f(x0,y0,z0); glVertex3f(x0,y1,z0); glVertex3f(x1,y1,z0);
    glVertex3f(x0,y0,z0); glVertex3f(x0,y0,z1); glVertex3f(x0,y1,z1); glVertex3f(x0,y1,z0);
    glVertex3f(x1,y0,z1); glVertex3f(x1,y0,z0); glVertex3f(x1,y1,z0); glVertex3f(x1,y1,z1);
    glVertex3f(x0,y1,z1); glVertex3f(x1,y1,z1); glVertex3f(x1,y1,z0); glVertex3f(x0,y1,z0);
    glVertex3f(x0,y0,z0); glVertex3f(x1,y0,z0); glVertex3f(x1,y0,z1); glVertex3f(x0,y0,z1);
    glEnd();
}

void coneTree(float x, float z, float scale, Season season, int kind) {
    color(0.25F, 0.15F, 0.08F);
    box(x, 0.0F, z, 0.34F*scale, 2.4F*scale, 0.34F*scale);

    float r=0.12F, g=0.34F, b=0.16F;
    if (season==Season::Autumn) { r=0.48F; g=0.27F; b=0.08F; }
    if (season==Season::Winter) { r=0.22F; g=0.29F; b=0.25F; }
    if (season==Season::Spring) { r=0.19F; g=0.39F; b=0.20F; }
    if (kind==1) { r*=0.85F; g*=0.9F; b*=0.8F; }

    for (int layer=0; layer<3; ++layer) {
        const float base=(1.2F+0.75F*layer)*scale;
        const float radius=(1.45F-0.30F*layer)*scale;
        color(r+layer*0.018F,g+layer*0.025F,b+layer*0.012F);
        glBegin(GL_TRIANGLES);
        glVertex3f(x-radius,base,z); glVertex3f(x+radius,base,z); glVertex3f(x,base+1.9F*scale,z);
        glVertex3f(x,base,z-radius); glVertex3f(x,base,z+radius); glVertex3f(x,base+1.9F*scale,z);
        glEnd();
    }
}

void shrub(float x, float z, float scale, Season season) {
    const float r = season==Season::Autumn ? 0.42F : 0.10F;
    const float g = season==Season::Autumn ? 0.25F : 0.29F;
    color(r,g,0.12F);
    for (int i=0;i<3;++i) {
        const float dx=(i-1)*0.42F*scale;
        glBegin(GL_TRIANGLES);
        glVertex3f(x+dx-0.38F*scale,0.0F,z);
        glVertex3f(x+dx+0.38F*scale,0.0F,z);
        glVertex3f(x+dx,0.95F*scale,z);
        glEnd();
    }
}

void boulder(float x, float z, float scale) {
    color(0.34F,0.36F,0.33F);
    glPushMatrix();
    glTranslatef(x,0.0F,z);
    glScalef(scale,scale*0.72F,scale*0.9F);
    box(0.0F,0.0F,0.0F,1.5F,1.0F,1.2F);
    glPopMatrix();
}

void fallenLog(float x, float z, float length) {
    color(0.29F,0.17F,0.09F);
    glPushMatrix();
    glTranslatef(x,0.28F,z);
    glRotatef(18.0F,0.0F,1.0F,0.0F);
    box(0.0F,0.0F,0.0F,length,0.48F,0.52F);
    glPopMatrix();
}

void deer(float x, float z, float elapsed) {
    // Low-poly deer with a small procedural walk cycle and head movement.
    const float gait=std::sin(elapsed*7.5F);
    const float bob=std::abs(std::sin(elapsed*7.5F))*0.045F;
    color(0.48F,0.29F,0.14F);
    box(x,0.95F+bob,z,1.65F,0.75F,0.62F);
    box(x+0.72F,1.25F+bob,z,0.42F,0.85F,0.42F);
    glPushMatrix();
    glTranslatef(x+0.92F,1.72F+bob,z);
    glRotatef(std::sin(elapsed*1.7F)*5.0F,0.0F,0.0F,1.0F);
    color(0.48F,0.29F,0.14F);
    box(0.0F,0.0F,0.0F,0.62F,0.48F,0.48F);
    color(0.78F,0.68F,0.48F);
    box(0.26F,0.04F,0.0F,0.10F,0.12F,0.12F);
    color(0.22F,0.14F,0.08F);
    for (int side=-1;side<=1;side+=2) {
        box(-0.18F,0.34F,side*0.27F,0.12F,0.28F,0.10F);
        box(-0.16F,0.57F,side*0.27F,0.08F,0.27F,0.08F);
    }
    glPopMatrix();
    color(0.22F,0.14F,0.08F);
    for (int leg=0;leg<4;++leg) {
        const float lx=x+(leg<2?-0.48F:0.48F);
        const float lz=z+(leg%2==0?-0.20F:0.20F);
        const float phase=(leg==0 || leg==3)?gait:-gait;
        glPushMatrix();
        glTranslatef(lx,0.88F+bob,lz);
        glRotatef(phase*19.0F,1.0F,0.0F,0.0F);
        box(0.0F,-0.88F,0.0F,0.16F,1.05F,0.16F);
        glPopMatrix();
    }
}

void mountain(float x, float z, float width, float height) {
    color(0.30F,0.35F,0.33F);
    glBegin(GL_TRIANGLES);
    glVertex3f(x-width,0,z); glVertex3f(x+width,0,z); glVertex3f(x,height,z);
    glEnd();
    color(0.72F,0.75F,0.72F);
    glBegin(GL_TRIANGLES);
    glVertex3f(x-width*0.22F,height*0.73F,z+0.02F);
    glVertex3f(x+width*0.22F,height*0.73F,z+0.02F);
    glVertex3f(x,height,z+0.02F);
    glEnd();
}

void cabin() {
    // Main log cabin, porch, roof and chimney.
    color(0.36F,0.22F,0.12F); box(13.0F,0.0F,3.0F,7.0F,3.4F,5.5F);
    color(0.25F,0.15F,0.09F);
    glBegin(GL_TRIANGLES);
    glVertex3f(9.2F,3.4F,0.2F); glVertex3f(16.8F,3.4F,0.2F); glVertex3f(13.0F,5.8F,0.2F);
    glVertex3f(9.2F,3.4F,5.8F); glVertex3f(16.8F,3.4F,5.8F); glVertex3f(13.0F,5.8F,5.8F);
    glEnd();
    color(0.29F,0.17F,0.09F); box(13.0F,0.0F,7.0F,8.0F,0.25F,2.0F);
    color(0.20F,0.18F,0.15F); box(15.5F,3.4F,4.4F,0.8F,2.7F,0.8F);
    color(0.16F,0.11F,0.08F); box(13.0F,0.0F,0.20F,1.0F,2.1F,0.12F);
    color(0.45F,0.65F,0.72F); box(10.5F,1.7F,0.18F,1.0F,0.9F,0.10F);
    color(0.45F,0.65F,0.72F); box(15.5F,1.7F,0.18F,1.0F,0.9F,0.10F);
}

struct Wildlife {
    float x = -11.0F;
    float z = -3.0F;
    float direction = 0.0F;
    float timer = 0.0F;
};

bool saveGame(const Camera& camera, Season season, const Survival& survival,
              const Wildlife& animal) {
    std::ofstream file("wild_frontier9.sav",std::ios::trunc);
    if (!file) return false;
    file << "WF9_SAVE_4\n";
    file << camera.x << ' ' << camera.y << ' ' << camera.z << ' '
         << camera.yaw << ' ' << camera.pitch << '\n';
    file << static_cast<int>(season) << ' ' << survival.health << ' '
         << survival.hunger << ' ' << survival.thirst << ' '
         << survival.stamina << ' ' << survival.berries << ' '
         << survival.elapsed << ' ' << survival.wood << ' '
         << survival.stone << '\n';
    file << survival.fireSites.size() << '\n';
    for (const Campfire& fire : survival.fireSites)
        file << fire.x << ' ' << fire.z << ' ' << fire.age << '\n';
    file << survival.woodenWalls.size() << '\n';
    for (const WoodenWall& wall : survival.woodenWalls)
        file << wall.x << ' ' << wall.z << ' ' << wall.yaw << '\n';
    file << animal.x << ' ' << animal.z << ' ' << animal.direction << ' '
         << animal.timer << '\n';
    return static_cast<bool>(file);
}

bool loadGame(Camera& camera, Season& season, Survival& survival,
              Wildlife& animal) {
    std::ifstream file("wild_frontier9.sav");
    std::string signature;
    if (!(file >> signature) || (signature != "WF9_SAVE_2" && signature != "WF9_SAVE_3" && signature != "WF9_SAVE_4")) return false;
    const bool legacySave = signature == "WF9_SAVE_2";
    const bool hasBerries = signature == "WF9_SAVE_4";

    Camera loadedCamera;
    Survival loadedSurvival;
    Wildlife loadedAnimal;
    int seasonValue = 0;
    std::size_t fireCount = 0;
    if (!(file >> loadedCamera.x >> loadedCamera.y >> loadedCamera.z
          >> loadedCamera.yaw >> loadedCamera.pitch
          >> seasonValue >> loadedSurvival.health >> loadedSurvival.hunger
          >> loadedSurvival.thirst))
        return false;
    if (!legacySave && !(file >> loadedSurvival.stamina)) return false;
    if (hasBerries && !(file >> loadedSurvival.berries)) return false;
    if (!(file >> loadedSurvival.elapsed >> loadedSurvival.wood
          >> loadedSurvival.stone >> fireCount)) return false;
    if (seasonValue < 0 || seasonValue > 3 || fireCount > 500) return false;
    if (!std::isfinite(loadedCamera.x) || !std::isfinite(loadedCamera.y) ||
        !std::isfinite(loadedCamera.z) || !std::isfinite(loadedCamera.yaw) ||
        !std::isfinite(loadedCamera.pitch) ||
        !std::isfinite(loadedSurvival.health) ||
        !std::isfinite(loadedSurvival.hunger) ||
        !std::isfinite(loadedSurvival.thirst) ||
        !std::isfinite(loadedSurvival.stamina) ||
        !std::isfinite(loadedSurvival.elapsed))
        return false;
    if (loadedSurvival.health < 0.0F || loadedSurvival.health > 100.0F ||
        loadedSurvival.hunger < 0.0F || loadedSurvival.hunger > 100.0F ||
        loadedSurvival.thirst < 0.0F || loadedSurvival.thirst > 100.0F ||
        loadedSurvival.stamina < 0.0F || loadedSurvival.stamina > 100.0F ||
        loadedSurvival.wood < 0 || loadedSurvival.stone < 0 ||
        loadedSurvival.berries < 0 || loadedSurvival.berries > 999)
        return false;

    loadedSurvival.fireSites.reserve(fireCount);
    for (std::size_t i=0; i<fireCount; ++i) {
        Campfire fire{};
        if (!(file >> fire.x >> fire.z >> fire.age) ||
            !std::isfinite(fire.x) || !std::isfinite(fire.z) ||
            !std::isfinite(fire.age))
            return false;
        loadedSurvival.fireSites.push_back(fire);
    }
    std::size_t wallCount = 0;
    if (!(file >> wallCount) || wallCount > 1000) return false;
    loadedSurvival.woodenWalls.reserve(wallCount);
    for (std::size_t i=0; i<wallCount; ++i) {
        WoodenWall wall{};
        if (!(file >> wall.x >> wall.z >> wall.yaw) ||
            !std::isfinite(wall.x) || !std::isfinite(wall.z) ||
            !std::isfinite(wall.yaw))
            return false;
        loadedSurvival.woodenWalls.push_back(wall);
    }
    if (!(file >> loadedAnimal.x >> loadedAnimal.z
          >> loadedAnimal.direction >> loadedAnimal.timer))
        return false;
    if (!std::isfinite(loadedAnimal.x) || !std::isfinite(loadedAnimal.z) ||
        !std::isfinite(loadedAnimal.direction) ||
        !std::isfinite(loadedAnimal.timer))
        return false;

    loadedSurvival.campfires = static_cast<int>(fireCount);
    camera = loadedCamera;
    season = static_cast<Season>(seasonValue);
    survival = std::move(loadedSurvival);
    animal = loadedAnimal;
    return true;
}


void updateWildlife(Wildlife& animal, const Camera& player, float dt) {
    animal.timer -= dt;
    const float dx = animal.x - player.x;
    const float dz = animal.z - player.z;
    const float distance = std::sqrt(dx*dx + dz*dz);
    if (distance < 10.0F) {
        animal.direction = std::atan2(dx, dz);
        animal.timer = 1.0F;
    } else if (animal.timer <= 0.0F) {
        animal.direction += std::sin(animal.x*0.31F + animal.z*0.17F)*0.8F;
        animal.timer = 2.0F + std::fmod(std::abs(animal.x*0.7F + animal.z), 3.0F);
    }
    if (distance < 18.0F) {
        const float speed = distance < 10.0F ? 5.0F : 1.0F;
        animal.x += std::sin(animal.direction)*speed*dt;
        animal.z += std::cos(animal.direction)*speed*dt;
    }
    animal.x = std::clamp(animal.x, -48.0F, 48.0F);
    animal.z = std::clamp(animal.z, -48.0F, 30.0F);
}

void drawCampfire(const Campfire& fire, float elapsed) {
    color(0.22F,0.20F,0.18F);
    for (int i=0;i<6;++i) {
        const float a=static_cast<float>(i)*kPi/3.0F;
        glPushMatrix();
        glTranslatef(fire.x,0.0F,fire.z);
        glRotatef(a*180.0F/kPi,0.0F,1.0F,0.0F);
        box(0.0F,0.12F,0.0F,1.15F,0.22F,0.22F);
        glPopMatrix();
    }
    const float flicker=0.12F*std::sin(elapsed*8.0F);
    color(0.95F,0.31F,0.04F);
    glBegin(GL_TRIANGLES);
    glVertex3f(fire.x-0.34F,0.22F,fire.z);
    glVertex3f(fire.x+0.34F,0.22F,fire.z);
    glVertex3f(fire.x,1.25F+flicker,fire.z);
    glEnd();
    color(1.0F,0.72F,0.12F);
    glBegin(GL_TRIANGLES);
    glVertex3f(fire.x-0.17F,0.24F,fire.z+0.02F);
    glVertex3f(fire.x+0.17F,0.24F,fire.z+0.02F);
    glVertex3f(fire.x,0.86F+flicker*0.6F,fire.z+0.02F);
    glEnd();
}

void drawWoodenWall(const WoodenWall& wall) {
    glPushMatrix();
    glTranslatef(wall.x,0.0F,wall.z);
    glRotatef(wall.yaw*180.0F/kPi,0.0F,1.0F,0.0F);
    color(0.38F,0.23F,0.12F);
    for (int row=0; row<5; ++row)
        box(0.0F,0.22F+row*0.46F,0.0F,3.4F,0.40F,0.22F);
    color(0.24F,0.15F,0.09F);
    box(-1.62F,0.0F,0.0F,0.18F,2.55F,0.32F);
    box(1.62F,0.0F,0.0F,0.18F,2.55F,0.32F);
    glPopMatrix();
}

void world(Season season, const Wildlife& animal, const Survival& survival, float elapsed) {
    if (season==Season::Winter) color(0.68F,0.72F,0.68F);
    else if (season==Season::Autumn) color(0.35F,0.30F,0.16F);
    else color(0.20F,0.32F,0.17F);
    glBegin(GL_QUADS);
    glVertex3f(-150,0,-150); glVertex3f(150,0,-150);
    glVertex3f(150,0,150); glVertex3f(-150,0,150);
    glEnd();

    for (int i=0;i<11;++i) mountain(-60.0F+i*12.0F,-65.0F,13.0F,18.0F+(i%4)*4.0F);

    // Tessellated lake surface with subtle animated wind ripples.
    color(0.10F,0.34F,0.45F);
    for (int row=0;row<12;++row) {
        const float z0=-34.0F+row*1.6F, z1=z0+1.6F;
        glBegin(GL_QUAD_STRIP);
        for (int col=0;col<=20;++col) {
            const float x=-20.0F+col*2.0F;
            const float wave0=0.04F+0.045F*std::sin(x*0.32F+elapsed*1.8F+z0*0.21F);
            const float wave1=0.04F+0.045F*std::sin(x*0.32F+elapsed*1.8F+z1*0.21F);
            glVertex3f(x,wave0,z0);
            glVertex3f(x,wave1,z1);
        }
        glEnd();
    }

    // A narrow stream joining the lake, animated with traveling ripples.
    color(0.13F,0.38F,0.48F);
    for (int segment=0;segment<20;++segment) {
        const float t0=static_cast<float>(segment)/20.0F;
        const float t1=static_cast<float>(segment+1)/20.0F;
        const float z0=-15.0F+t0*30.0F, z1=-15.0F+t1*30.0F;
        const float center0=-1.0F+2.0F*t0, center1=-1.0F+2.0F*t1;
        const float ripple0=0.035F+0.025F*std::sin(elapsed*2.8F-segment*0.55F);
        const float ripple1=0.035F+0.025F*std::sin(elapsed*2.8F-(segment+1)*0.55F);
        glBegin(GL_QUADS);
        glVertex3f(center0-2.0F,ripple0,z0);
        glVertex3f(center0+2.0F,ripple0,z0);
        glVertex3f(center1+2.0F,ripple1,z1);
        glVertex3f(center1-2.0F,ripple1,z1);
        glEnd();
    }

    // Natural path leading from the cabin toward the water.
    color(0.38F,0.32F,0.22F);
    glBegin(GL_QUADS);
    glVertex3f(7.0F,0.025F,12.0F); glVertex3f(10.0F,0.025F,12.0F);
    glVertex3f(3.0F,0.025F,-15.0F); glVertex3f(-1.0F,0.025F,-15.0F);
    glEnd();

    for (int row=0;row<9;++row) {
        for (int col=0;col<15;++col) {
            const float x=-42.0F+col*6.0F+(row%2)*2.0F;
            const float z=12.0F-row*8.0F;
            if (z<-12.0F && x>-22.0F && x<22.0F) continue;
            coneTree(x,z,0.78F+((row+col)%3)*0.13F,season,(row+col)%2);
        }
    }
    // Ground detail: shrubs, stones and fallen timber.
    for (int i=0;i<18;++i) {
        const float x=-28.0F+(i%9)*7.0F;
        const float z=18.0F-(i/9)*13.0F;
        shrub(x,z,0.8F+(i%3)*0.15F,season);
    }
    boulder(-9.0F,4.0F,1.8F);
    boulder(20.0F,-5.0F,1.4F);
    boulder(-25.0F,-8.0F,1.2F);
    fallenLog(-14.0F,8.0F,3.8F);
    fallenLog(23.0F,10.0F,4.5F);
    deer(animal.x,animal.z,elapsed);
    for (const Campfire& fire : survival.fireSites) drawCampfire(fire,survival.elapsed);
    for (const WoodenWall& wall : survival.woodenWalls) drawWoodenWall(wall);
    cabin();
}

void collectNearby(const Camera& camera, Survival& survival) {
    float nearestTree = 9999.0F;
    for (int row=0; row<9; ++row) {
        for (int col=0; col<15; ++col) {
            const float x=-42.0F+col*6.0F+(row%2)*2.0F;
            const float z=12.0F-row*8.0F;
            if (z<-12.0F && x>-22.0F && x<22.0F) continue;
            nearestTree=std::min(nearestTree,distanceXZ(camera.x,camera.z,x,z));
        }
    }
    const float rockDistances[] = {
        distanceXZ(camera.x,camera.z,-9.0F,4.0F),
        distanceXZ(camera.x,camera.z,20.0F,-5.0F),
        distanceXZ(camera.x,camera.z,-25.0F,-8.0F)
    };
    const float nearestRock=*std::min_element(std::begin(rockDistances),std::end(rockDistances));
    if (nearestTree < 3.4F && nearestTree <= nearestRock) {
        ++survival.wood;
        std::cout << "Collected wood. Total: " << survival.wood << '\n';
    } else if (nearestRock < 3.8F) {
        ++survival.stone;
        std::cout << "Collected stone. Total: " << survival.stone << '\n';
    } else {
        std::cout << "Move closer to a tree or rock to gather resources.\n";
    }
}

const char* seasonName(Season s) {
    switch(s) {
        case Season::Spring: return "Spring";
        case Season::Summer: return "Summer";
        case Season::Autumn: return "Autumn";
        case Season::Winter: return "Winter";
    }
    return "Unknown";
}
} // namespace

int main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS|SDL_INIT_TIMER)!=0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << '\n';
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);

    SDL_Window* window=SDL_CreateWindow(
        "WILD FRONTIER9 - Survival Prototype",
        SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,kStartWidth,kStartHeight,
        SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI
    );
    if (!window) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << '\n';
        SDL_Quit(); return 1;
    }

    SDL_GLContext context=SDL_GL_CreateContext(window);
    if (!context) {
        std::cerr << "SDL_GL_CreateContext failed: " << SDL_GetError() << '\n';
        SDL_DestroyWindow(window); SDL_Quit(); return 1;
    }
    SDL_GL_SetSwapInterval(1);
    SDL_SetRelativeMouseMode(SDL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    Camera camera;
    Season season=Season::Summer;
    Survival survival;
    Wildlife deerAnimal;
    bool running=true;
    Uint64 last=SDL_GetTicks64();

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type==SDL_QUIT) running=false;
            if (event.type==SDL_MOUSEMOTION) {
                camera.yaw += static_cast<float>(event.motion.xrel)*0.0025F;
                camera.pitch = std::clamp(camera.pitch-static_cast<float>(event.motion.yrel)*0.0025F,-0.85F,0.85F);
            }
            if (event.type==SDL_KEYDOWN) {
                if (event.key.keysym.sym==SDLK_ESCAPE) running=false;
                if (event.key.keysym.sym==SDLK_1) season=Season::Spring;
                if (event.key.keysym.sym==SDLK_2) season=Season::Summer;
                if (event.key.keysym.sym==SDLK_3) season=Season::Autumn;
                if (event.key.keysym.sym==SDLK_4) season=Season::Winter;
                if (event.key.keysym.sym==SDLK_LEFT) camera.yaw-=0.08F;
                if (event.key.keysym.sym==SDLK_RIGHT) camera.yaw+=0.08F;
                if (event.key.keysym.sym==SDLK_F5) {
                    std::cout << (saveGame(camera,season,survival,deerAnimal)
                        ? "Game saved to wild_frontier9.sav.\n"
                        : "Could not save game.\n");
                }
                if (event.key.keysym.sym==SDLK_F9) {
                    std::cout << (loadGame(camera,season,survival,deerAnimal)
                        ? "Game loaded.\n"
                        : "No valid save found.\n");
                }
                if (event.key.keysym.sym==SDLK_b) {
                    if (survival.wood>=4) {
                        const float placeX=camera.x+std::sin(camera.yaw)*3.5F;
                        const float placeZ=camera.z-std::cos(camera.yaw)*3.5F;
                        survival.wood-=4;
                        survival.woodenWalls.push_back({placeX,placeZ,camera.yaw});
                        std::cout << "Built a wooden wall.\n";
                    } else {
                        std::cout << "Wooden wall recipe: 4 wood.\n";
                    }
                }
                if (event.key.keysym.sym==SDLK_e) collectNearby(camera,survival);
                if (event.key.keysym.sym==SDLK_r) {
                    if (camera.x>-22.0F && camera.x<22.0F && camera.z>-36.0F && camera.z<-13.0F) {
                        survival.thirst=std::min(100.0F,survival.thirst+35.0F);
                        std::cout << "Fresh water collected.\n";
                    } else {
                        std::cout << "Find the lake to refill your water.\n";
                    }
                }
                if (event.key.keysym.sym==SDLK_f) {
                    bool nearFood=false;
                    for (int i=0;i<18;++i) {
                        const float x=-28.0F+(i%9)*7.0F;
                        const float z=18.0F-(i/9)*13.0F;
                        if (distanceXZ(camera.x,camera.z,x,z)<4.0F) nearFood=true;
                    }
                    if (nearFood) {
                        survival.berries=std::min(999,survival.berries+1);
                        std::cout << "Collected one berry portion. Use G to eat it.\n";
                    } else {
                        std::cout << "Search near a berry shrub to forage.\n";
                    }
                }
                if (event.key.keysym.sym==SDLK_g) {
                    if (survival.berries > 0) {
                        --survival.berries;
                        survival.hunger=std::min(100.0F,survival.hunger+25.0F);
                        std::cout << "Ate forest berries. Hunger restored.\n";
                    } else {
                        std::cout << "No berries in your inventory. Search shrubs with F.\n";
                    }
                }
                if (event.key.keysym.sym==SDLK_c) {
                    if (survival.wood>=3 && survival.stone>=2) {
                        survival.wood-=3;
                        survival.stone-=2;
                        ++survival.campfires;
                        survival.fireSites.push_back({camera.x,camera.z,0.0F});
                        std::cout << "Crafted a campfire. Campfires: " << survival.campfires << '\n';
                    } else {
                        std::cout << "Campfire recipe: 3 wood + 2 stone.\n";
                    }
                }
            }
        }

        const Uint64 now=SDL_GetTicks64();
        const float dt=std::min(static_cast<float>(now-last)/1000.0F,0.05F);
        last=now;
        survival.elapsed += dt;
        updateWildlife(deerAnimal,camera,dt);
        survival.hunger = std::max(0.0F,survival.hunger-dt*0.035F);
        survival.thirst = std::max(0.0F,survival.thirst-dt*0.055F);
        if (survival.hunger<=0.0F || survival.thirst<=0.0F)
            survival.health=std::max(0.0F,survival.health-dt*0.12F);
        for (const Campfire& fire : survival.fireSites) {
            if (distanceXZ(camera.x,camera.z,fire.x,fire.z)<4.0F)
                survival.health=std::min(100.0F,survival.health+dt*0.025F);
        }
        const Uint8* keys=SDL_GetKeyboardState(nullptr);
        const float fx=std::sin(camera.yaw), fz=-std::cos(camera.yaw);
        const float rx=std::cos(camera.yaw), rz=std::sin(camera.yaw);
        const bool moving = keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_A] ||
                            keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_D];
        const bool sprinting = moving &&
            (keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]) &&
            survival.stamina > 0.0F;
        const float speed = sprinting ? kMoveSpeed * 1.65F : kMoveSpeed;
        if (sprinting) survival.stamina = std::max(0.0F, survival.stamina - dt * 22.0F);
        else survival.stamina = std::min(100.0F, survival.stamina + dt * 14.0F);
        const float step=speed*dt;
        if (keys[SDL_SCANCODE_W]) { camera.x+=fx*step; camera.z+=fz*step; }
        if (keys[SDL_SCANCODE_S]) { camera.x-=fx*step; camera.z-=fz*step; }
        if (keys[SDL_SCANCODE_A]) { camera.x-=rx*step; camera.z-=rz*step; }
        if (keys[SDL_SCANCODE_D]) { camera.x+=rx*step; camera.z+=rz*step; }

        int width=0,height=0;
        SDL_GL_GetDrawableSize(window,&width,&height);
        height=std::max(height,1);
        glViewport(0,0,width,height);
        const float dayPhase=std::fmod(survival.elapsed,1440.0F)/1440.0F;
        const float daylight=std::clamp(0.14F+0.86F*
            (0.5F+0.5F*std::cos((dayPhase-0.5F)*2.0F*kPi)),0.12F,1.0F);
        float skyR=0.48F,skyG=0.68F,skyB=0.82F;
        if (season==Season::Winter) { skyR=0.62F; skyG=0.73F; skyB=0.84F; }
        else if (season==Season::Autumn) { skyR=0.72F; skyG=0.54F; skyB=0.32F; }
        glClearColor(skyR*daylight,skyG*daylight,skyB*daylight,1.0F);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        setPerspective(70.0F,static_cast<float>(width)/static_cast<float>(height),0.1F,240.0F);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glRotatef(camera.pitch*180.0F/kPi,1,0,0);
        glRotatef(-camera.yaw*180.0F/kPi,0,1,0);
        glTranslatef(-camera.x,-camera.y,-camera.z);
        world(season,deerAnimal,survival,survival.elapsed);

        const int dayMinutes=static_cast<int>(survival.elapsed/60.0F);
        const int gameHour=(dayMinutes%24);
        const int gameMinute=static_cast<int>(survival.elapsed)%60;
        const std::string clock=(gameHour<10?"0":"")+std::to_string(gameHour)+":"+
            (gameMinute<10?"0":"")+std::to_string(gameMinute);
        const std::string title="WILD FRONTIER9 | "+std::string(seasonName(season))+
            " | HP "+std::to_string(static_cast<int>(survival.health))+
            " HUN "+std::to_string(static_cast<int>(survival.hunger))+
            " THI "+std::to_string(static_cast<int>(survival.thirst))+
            " STA "+std::to_string(static_cast<int>(survival.stamina))+
            " | Wood "+std::to_string(survival.wood)+
            " Stone "+std::to_string(survival.stone)+
            " Berries "+std::to_string(survival.berries)+
            " Fire "+std::to_string(survival.campfires)+
            " | Day "+std::to_string(1+dayMinutes/24)+" "+clock+
            " | E gather F forage G eat | C craft | B build wall | Shift sprint | F5 save F9 load | WASD move";
        SDL_SetWindowTitle(window,title.c_str());
        SDL_GL_SwapWindow(window);
    }

    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
