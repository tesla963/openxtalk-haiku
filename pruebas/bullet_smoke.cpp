#include <btBulletDynamicsCommon.h>
#include <chrono>
#include <cmath>
#include <cstdio>

int main() {
    auto* config = new btDefaultCollisionConfiguration();
    auto* dispatcher = new btCollisionDispatcher(config);
    auto* broadphase = new btDbvtBroadphase();
    auto* solver = new btSequentialImpulseConstraintSolver();
    auto* world = new btDiscreteDynamicsWorld(dispatcher, broadphase, solver, config);

    const double g = 9.81;
    const double y0 = 1.0;
    const double mass = 1.0;
    const double dt = 0.005;
    const int steps = 200;

    world->setGravity(btVector3(0, -g, 0));

    auto* sphereShape = new btSphereShape(btScalar(0.1));
    btTransform startTransform;
    startTransform.setIdentity();
    startTransform.setOrigin(btVector3(0, y0, 0));

    btVector3 localInertia(0, 0, 0);
    sphereShape->calculateLocalInertia(mass, localInertia);
    auto* motionState = new btDefaultMotionState(startTransform);
    btRigidBody::btRigidBodyConstructionInfo rbInfo(mass, motionState, sphereShape, localInertia);
    auto* body = new btRigidBody(rbInfo);
    body->setDamping(0, 0);
    world->addRigidBody(body);

    const double E0 = mass * g * y0;
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < steps; ++i) {
        world->stepSimulation(btScalar(dt), 0, btScalar(dt));
    }
    auto t1 = std::chrono::steady_clock::now();
    double total_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double ms_per_step = total_ms / steps;

    btTransform tr;
    body->getMotionState()->getWorldTransform(tr);
    double y_final = static_cast<double>(tr.getOrigin().getY());
    double vy_final = static_cast<double>(body->getLinearVelocity().getY());

    double y_teo = y0 - 0.5 * g * (steps * dt) * (steps * dt);
    double vy_teo = -g * (steps * dt);
    double err_y_pct = std::fabs((y_final - y_teo) / y_teo) * 100.0;

    double Ec = 0.5 * mass * vy_final * vy_final;
    double Ep = mass * g * y_final;
    double E_final = Ec + Ep;
    double err_E_pct = std::fabs((E_final - E0) / E0) * 100.0;

    printf("btScalar_bytes=%zu\n", sizeof(btScalar));
    printf("steps=%d dt=%.4fs T=%.3fs\n", steps, dt, steps * dt);
    printf("y_final=%.6f m | y_teo=%.6f m | err_y=%.4f%%\n", y_final, y_teo, err_y_pct);
    printf("vy_final=%.6f m/s | vy_teo=%.6f m/s\n", vy_final, vy_teo);
    printf("E0=%.6f J | Ec=%.6f J | Ep=%.6f J | E_final=%.6f J | drift_E=%.4f%%\n", E0, Ec, Ep, E_final, err_E_pct);
    printf("total_ms=%.4f ms | ms_per_step=%.6f ms/step\n", total_ms, ms_per_step);

    world->removeRigidBody(body);
    delete body;
    delete motionState;
    delete sphereShape;
    delete world;
    delete solver;
    delete broadphase;
    delete dispatcher;
    delete config;
    return (err_y_pct < 1.0) ? 0 : 1;
}
