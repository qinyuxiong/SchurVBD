#include "StaticObject.h"
#include "../rendering/GlMesh.h"
#include <gtc/matrix_transform.hpp>
#include <gtc/quaternion.hpp>

StaticObject::StaticObject()
	: position(0.0f, 0.0f, 0.0f)
	, rotation(glm::identity<glm::quat>())
	, scale(1.0f, 1.0f, 1.0f)
	, transform(glm::mat4(1.0f))
	, transformDirty(true)
{
}

StaticObject::~StaticObject()
{
}

void StaticObject::setMesh(GlMesh* mesh)
{
	this->mesh.reset(mesh);
}

GlMesh* StaticObject::getMesh() const
{
	return mesh.get();
}

void StaticObject::setPosition(const glm::vec3& position)
{
	this->position = position;
	transformDirty = true;
}

void StaticObject::setRotation(const glm::quat& rotation)
{
	this->rotation = rotation;
	transformDirty = true;
}

void StaticObject::setScale(const glm::vec3& scale)
{
	this->scale = scale;
	transformDirty = true;
}

void StaticObject::setScale(float uniformScale)
{
	this->scale = glm::vec3(uniformScale, uniformScale, uniformScale);
	transformDirty = true;
}

const glm::vec3& StaticObject::getPosition() const
{
	return position;
}

const glm::quat& StaticObject::getRotation() const
{
	return rotation;
}

const glm::vec3& StaticObject::getScale() const
{
	return scale;
}

void StaticObject::setTransform(const glm::mat4& transform)
{
	this->transform = transform;
	transformDirty = false;
}

void StaticObject::updateTransform()
{
	if (!transformDirty)
		return;

	glm::mat4 translation = glm::translate(glm::mat4(1.0f), position);
	glm::mat4 rotationMat = glm::mat4_cast(rotation);
	glm::mat4 scaling = glm::scale(glm::mat4(1.0f), scale);

	transform = translation * rotationMat * scaling;
	transformDirty = false;
}

glm::mat4 StaticObject::getTransform() const
{
	return transform;
}

void StaticObject::draw()
{
	if (mesh)
		mesh->draw();
}

StaticObject* StaticObject::createSphere(float radius, int sectors, int stacks)
{
	StaticObject* obj = new StaticObject();
	obj->setMesh(GlMesh::Sphere(radius, sectors, stacks));
	return obj;
}

StaticObject* StaticObject::createPlane(float scale)
{
	StaticObject* obj = new StaticObject();
	obj->setMesh(GlMesh::Plane(scale));
	return obj;
}

StaticObject* StaticObject::createScreenQuad()
{
	StaticObject* obj = new StaticObject();
	obj->setMesh(GlMesh::ScreenQuad());
	return obj;
}

StaticObject* StaticObject::createCube(float size)
{
	StaticObject* obj = new StaticObject();
	obj->setMesh(GlMesh::Cube(size));
	return obj;
}

StaticObject* StaticObject::createCylinder(float radius, float height, int sectors)
{
	StaticObject* obj = new StaticObject();
	obj->setMesh(GlMesh::Cylinder(radius, height, sectors));
	return obj;
}
