#include <CommonOGRE/ogremovementcontroller.hpp>
#include <CommonOGRE/ogreinputhandler.hpp>
#include <cassert>

// ---
void OGRECameraWrapper::setPosition (const QGAMES::Position& pos)
{
	assert (_ogreCamera != NULL);
	Ogre::SceneNode* cameraNode = _ogreCamera -> getParentSceneNode ();
	assert (cameraNode != NULL);

	cameraNode -> setPosition (Ogre::Vector3
		(Ogre::Real (pos.posX ()), Ogre::Real (pos.posY ()), Ogre::Real (pos.posZ ())));
}

// ---
void OGRECameraWrapper::setOrientation (const QGAMES::Vector& orientation, const QGAMES::Vector&)
{
	assert (_ogreCamera != NULL);
	Ogre::SceneNode* cameraNode = _ogreCamera -> getParentSceneNode ();
	assert (cameraNode != NULL);

	cameraNode -> setDirection (Ogre::Vector3
		(Ogre::Real (orientation.posX ()), Ogre::Real (orientation.posY ()),
		 Ogre::Real (orientation.posZ ())),
		Ogre::Node::TS_WORLD, Ogre::Vector3::NEGATIVE_UNIT_Z);
}

// ---
void OGREFreeMovementCamera::updatePositions ()
{
	Ogre::FrameEvent* lEvnt = ((OGREInputHandler*) inputHandler ()) -> 
		handler () -> lastFrameEvent ();
	if (lEvnt == NULL)
		return; // Nothing to do with no event
	_timeBetweenTwoFrames = lEvnt -> timeSinceLastFrame; // Important for the next method...
	QGAMES::FreeMovementCamera::updatePositions ();
}
