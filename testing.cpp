#include <iostream>

#include "GOL.h"

/// ASTEROIDS WITH GOL ///

GOL::ControllerManager contrManager;
GOL::Random rng;

GOL::Graphic playerGraphic;
GOL::Graphic ufoGraphic;
GOL::Graphic bulletGraphic;
GOL::Graphic asteroidGraphic;

constexpr GOL::Color asteroidColor = GOL::White;
constexpr GOL::Color ufoColor = GOL::Green;
constexpr GOL::Color bulletColor = GOL::Yellow;
constexpr GOL::Color playerColor = GOL::Blue;
constexpr GOL::Color boostColor = GOL::Cyan;
constexpr std::array<float, 3> asteroidScale = {1.f, 1.5f, 3.f};

class Asteroid : public GOL::Object {
private:
    float speed;
    float movementDirection;

    bool wentOffCanvas = false;
public:
    int tier;

    void tick(float dt) {
        float distanceToMove = dt * speed;
        GOL::Vec2F pos = this->getPosition() + GOL::moveVector(distanceToMove, movementDirection);

        // wrap each axis independently once the sprite is fully off the canvas. claude helped here
        GOL::Vec2F margin = this->getSourceGraphic().getSize() * asteroidScale[tier];
        GOL::Vec2F span = GOL::CanvasSize + 2.f * margin;

        if (pos.x < -margin.x)                       pos.x += span.x;
        else if (pos.x > GOL::CanvasSize + margin.x) pos.x -= span.x;

        if (pos.y < -margin.y)                       pos.y += span.y;
        else if (pos.y > GOL::CanvasSize + margin.y) pos.y -= span.y;

        this->setPosition(pos);
    }

    Asteroid(float speed, float movementDirection, int tier, GOL::Vec2F startingPosition, float spriteRotation) : GOL::Object(asteroidGraphic) {
        this->speed = speed;
        this->movementDirection = movementDirection;
        this->tier = tier;
        this->setPosition(startingPosition);
        this->setRotation(spriteRotation);
        this->setScale({asteroidScale[tier], asteroidScale[tier]});
    }
    Asteroid() = default;
};

std::vector<Asteroid> asteroids;

class Bullet : public GOL::Object {
private:
    float speed;
public:
    bool isUFOProjectile;

    void tick(float dt) {
        float distanceToMove = dt * speed;
        this->setPosition(this->getPosition() + GOL::moveVector(distanceToMove, this->getRotation()));
    }

    Bullet(float speed, bool isUFOProjectile, GOL::Vec2F startingPosition, float startingAngle) : GOL::Object(bulletGraphic) {
        this->speed = speed;
        this->isUFOProjectile = isUFOProjectile;
        this->setPosition(startingPosition);
        this->setRotation(startingAngle);
    }
};

std::vector<Bullet> bullets;

class Player : public GOL::Object {
private:
    float boostStrength = 50.f; // speed per second
    float speedCap = 500.f;
    float rotationSpeed = 360.f; // degrees per second
    float shootCooldown;

    GOL::Vec2F movementForce;
    float shootTimer = 0.f;
    int controllerID;
public:

    void tick(float dt) {
        bool shootActive = contrManager.isButtonPressed(controllerID, GOL::ControllerButton::DIAMOND_BOTTOM);
        float boostActive = contrManager.getAxisValue(controllerID, GOL::ControllerAxis::RIGHT_PEDAL);

        if (shootTimer >= shootCooldown && shootActive) {
            // nhoot the sigger
        }

        this->setSourceGraphic(playerGraphic);
        if (boostActive >= 0.1f) {
            auto& src = this->getSourceGraphic();

            src.addLine({{0.f, src.getSize().y/2.f}, {0.f - (boostActive * 50.f), src.getSize().y/2.f}}, 1);
            src.setColor(boostColor, 1);
        }
    }

    Player(int controllerID, float boostStrength, float speedCap, float rotationSpeed, float shootCooldown, GOL::Vec2F startingPosition, float startingAngle) : GOL::Object(playerGraphic) {
        this->controllerID = controllerID;
        this->boostStrength = boostStrength;
        this->speedCap = speedCap;
        this->rotationSpeed = rotationSpeed;
        this->shootCooldown = shootCooldown;
        this->setPosition(startingPosition);
        this->setRotation(startingAngle);
    }
};

class UFO : public GOL::Object {
private:
    float speed;
    float movementDirection;
    float turnCooldown;
    float shootCooldown;

    float turnTimer = 0.f;
    float shootTimer = 0.f;
public:

    void tick(float dt) {
        turnTimer += dt;
        if (turnTimer >= turnCooldown) {
            turnTimer -= turnCooldown;
            movementDirection = rng.getFloat(0.f, 360.f);
        }

        float distanceToMove = dt * speed;
        this->setPosition(this->getPosition() + GOL::moveVector(distanceToMove, movementDirection));

        shootTimer += dt;
        if (shootTimer >= shootCooldown) {
            shootTimer -= shootCooldown;
            // shoot
        }
    }

    UFO(float speed, float turnCooldown, float shootCooldown, GOL::Vec2F startingPosition, float movementDirection) : GOL::Object(ufoGraphic) {
        this->speed = speed;
        this->turnCooldown = turnCooldown;
        this->shootCooldown = shootCooldown;
        this->movementDirection = movementDirection;
        this->setPosition(startingPosition);

    }
};

std::vector<UFO> ufos;
std::vector<Player> players;

void generateLevel(int level) {
    int asteroidCount = 3 + level;
    GOL::Vec2F asteroidSpeedRange = {100.f, 400.f};
    asteroidSpeedRange *= (level * 0.3f);
    GOL::Vec2F asteroidPositionRange = {0.f, GOL::CanvasSize};

    asteroids.clear();

    for(int i = 0; i < asteroidCount; i++) {

        Asteroid newAsteroid;

        auto collidesWithAnyPlayer = [&](Asteroid a) {
            a.setScale({5.f, 5.f});
            for (auto& p : players)
                if (p.collidesWith(a))
                    return true;
            return false;
        };

        do {
            float speed = rng.getFloat(asteroidSpeedRange.x, asteroidSpeedRange.y);
            float dir = rng.getFloat(0.f, 360.f);

            GOL::Vec2F newPos =
            {rng.getFloat(asteroidPositionRange.x, asteroidPositionRange.y), rng.getFloat(asteroidPositionRange.x, asteroidPositionRange.y)};

            newAsteroid = Asteroid(speed, dir, 2, newPos, rng.getFloat(0.f, 360.f));
        } while (collidesWithAnyPlayer(newAsteroid));

        asteroids.emplace_back(newAsteroid);
    }
}

void doCollisions() {
    for(int i = 0; i < bullets.size(); i++) {
        auto bul = bullets[i];
        bool bulletNoLongerExists = false;

        for(int j = 0; j < players.size(); j++) {
            if(bul.collidesWith(players[j]) && bul.isUFOProjectile) {
                players.erase(players.begin() + j);
                bullets.erase(bullets.begin() + i);
                j--;
                i--;
                bulletNoLongerExists = true;
                break;
            }
        }
        if(bulletNoLongerExists) continue;

        for(int j = 0; j < asteroids.size(); j++) {
            if(bul.collidesWith(asteroids[j])) {
                // do stuff
                asteroids.erase(asteroids.begin() + j);
                bullets.erase(bullets.begin() + i);
                j--;
                i--;
                bulletNoLongerExists = true;
                break;
            }
        }
        if(bulletNoLongerExists) continue;
    }
}

int main() {

    if(contrManager.getControllerCount() <= 0) {
        std::cerr << "No controllers connected!";
        return 1;
    }

    // set up connection with the laser projector
    GOL::Projector projector;

    if(!projector.setDevice(0)) {
        std::cerr << "Device invalid!";
        return 1;
    }
    projector.setFramerate(50);
    projector.setScanrate(15000);

    playerGraphic.loadFromFile("playerShip.ild", 0, 5);
    playerGraphic.setColor(playerColor, 0);

    bulletGraphic.addLine({{0.f, 0.f}, {0.f, 0.f}}, 0);
    bulletGraphic.setColor(bulletColor, 0);

    asteroidGraphic.loadFromFile("asteroid.ild", 0, 5);
    asteroidGraphic.setColor(asteroidColor, 0);

    ufoGraphic.loadFromFile("ufoShip.ild", 0, 5);
    ufoGraphic.setColor(ufoColor, 0);

    for(int i = 0; i < contrManager.getControllerCount(); i++) {
        players.emplace_back(Player(i, 50.f, 500.f, 360.f, 0.3f, GOL::CanvasCenter, rng.getFloat(0.f, 360.f)));
    }

    // create timer for measuring time between frames
    GOL::Timer deltaTimer;

    int level = 0;
    float intervalBetweenLevels = 5.f;
    float betweenLevelsTimer = 0.f;

    // game loop, pressing touchpad on controller 0 exits
    while(!contrManager.isButtonPressed(0, GOL::ControllerButton::TOUCHPAD)) {
        contrManager.updateInputs();

        float dt = std::min(deltaTimer.getTimeAsSeconds(), 1.f/projector.getFramerate()*2.f);
        deltaTimer.restart();

        if(asteroids.size() <= 0) {
            betweenLevelsTimer += dt;
            if(betweenLevelsTimer >= intervalBetweenLevels) {
                level++;
                generateLevel(level);
                betweenLevelsTimer = 0.f;
            }
        }

        for(auto& player : players) {
            player.tick(dt);
        }
        for(auto& ufo: ufos) {
            ufo.tick(dt);
        }
        for(auto& bullet : bullets) {
            bullet.tick(dt);
        }
        for(auto& asteroid : asteroids) {
            asteroid.tick(dt);
        }

        doCollisions();

        for(auto& asteroid : asteroids) {
            projector.draw(asteroid);
        }
        for(auto& bullet : bullets) {
            projector.draw(bullet);
        }
        for(auto& player : players) {
            projector.draw(player);
        }
        for(auto& ufo: ufos) {
            projector.draw(ufo);
        }

        projector.pushFrame();
    }

    return 0;
}