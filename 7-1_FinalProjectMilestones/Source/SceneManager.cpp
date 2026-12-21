///////////////////////////////////////////////////////////////////////////////
// shadermanager.cpp
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager *pShaderManager) : m_loadedTextures(0) {
 
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.ambientColor = m_objectMaterials[index].ambientColor;
			material.ambientStrength = m_objectMaterials[index].ambientStrength;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationX * rotationY * rotationZ * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
			m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/

//Define Object Materials

void SceneManager::DefineObjectMaterials()
{
	// wooden furniture material
	OBJECT_MATERIAL woodMaterial;
	woodMaterial.ambientColor = glm::vec3(0.4f, 0.25f, 0.1f);
	woodMaterial.ambientStrength = 0.3f;
	woodMaterial.diffuseColor = glm::vec3(0.8f, 0.6f, 0.4f);
	woodMaterial.specularColor = glm::vec3(0.3f, 0.3f, 0.3f);
	woodMaterial.shininess = 16.0f;
	woodMaterial.tag = "wood";

	m_objectMaterials.push_back(woodMaterial);

	// bedding material
	OBJECT_MATERIAL beddingMaterial;
	beddingMaterial.ambientColor = glm::vec3(0.3f, 0.4f, 0.4f);
	beddingMaterial.ambientStrength = 0.3f;
	beddingMaterial.diffuseColor = glm::vec3(0.7f, 0.8f, 0.8f);
	beddingMaterial.specularColor = glm::vec3(0.1f, 0.1f, 0.1f);
	beddingMaterial.shininess = 8.0f;
	beddingMaterial.tag = "bedding";

	m_objectMaterials.push_back(beddingMaterial);

	// glass vase material
	OBJECT_MATERIAL glassMaterial;
	glassMaterial.ambientColor = glm::vec3(0.8f, 0.72f, 0.55f);
	glassMaterial.ambientStrength = 0.15f;
	glassMaterial.diffuseColor = glm::vec3(1.0f, 0.9f, 0.72f);
	glassMaterial.specularColor = glm::vec3(1.0f, 1.0f, 1.0f);
	glassMaterial.shininess = 96.0f;
	glassMaterial.tag = "glass";

	m_objectMaterials.push_back(glassMaterial);
}

// light visuals and positioning

void SceneManager::SetupSceneLights()
{
	// set the position of the light source

	m_pShaderManager->setVec3Value("lightSources[0].position",
		glm::vec3(5.0f, 10.0f, 5.0f));

	// ambient light: provides general illumination

	m_pShaderManager->setVec3Value("lightSources[0].ambientColor",
		glm::vec3(0.2f, 0.2f, 0.2f));

	// diffuse light: provides the main visible illumination

	m_pShaderManager->setVec3Value("lightSources[0].diffuseColor",
		glm::vec3(0.8f, 0.8f, 0.8f));

	// specular light: creates highlights on surfaces

	m_pShaderManager->setVec3Value("lightSources[0].specularColor",
		glm::vec3(1.0f, 1.0f, 1.0f));

	// the focal strength of the light

	m_pShaderManager->setFloatValue("lightSources[0].focalStrength", 32.0f);

	// the intensity of specular highlights

	m_pShaderManager->setFloatValue("lightSources[0].specularIntensity", 1.0f);
}


/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// loads materials before scene renders

	DefineObjectMaterials();

	SetupSceneLights();

	// enable lighting

	m_pShaderManager->setIntValue("bUseLighting", true);

	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadSphereMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadTaperedCylinderMesh();
	m_basicMeshes->LoadSphereMesh();

	// load textures
	CreateGLTexture("texture/wood.jpg", "wood");
	CreateGLTexture("texture/floor.jpg", "floor");
	BindGLTextures();
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by 
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.						***/
	/******************************************************************/
	// set the XYZ scale for the mesh

	scaleXYZ = glm::vec3(10.3f, 1.0f, 5.3f);

	// set the XYZ rotation for the mesh

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh

	positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	
	SetShaderTexture("floor");
	SetShaderMaterial("wood");
	
	// draw the mesh with transformation values

	m_basicMeshes->DrawPlaneMesh();

	// Bed frame

	scaleXYZ = glm::vec3(4.5f, 0.5f, 3.0f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-7.75f, 0.8f, -3.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);


	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// outermost foot of bed leg 

	scaleXYZ = glm::vec3(0.4f, 2.0f, 0.4f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-5.625f, 0.25f, -2.125f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// inner foot of bed leg

	scaleXYZ = glm::vec3(0.4f, 2.0f, 0.4f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-5.625f, 0.25f, -4.875f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// headboard leg outter

	scaleXYZ = glm::vec3(0.4f, 4.0f, 0.4f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.7f, 0.25f, -2.2f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// headboard leg inner

	scaleXYZ = glm::vec3(0.4f, 4.0f, 0.4f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.7f, 0.25f, -4.875f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// headboard top

	scaleXYZ = glm::vec3(0.3f, 0.3f, 3.0f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.7f, 2.0f, -3.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// mattress

	scaleXYZ = glm::vec3(4.0f, 0.3f, 2.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-7.75f, 1.3f, -3.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("bedding");
	SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);

	m_basicMeshes->DrawBoxMesh();

	// blanket

	scaleXYZ = glm::vec3(2.8f, 0.5f, 2.7f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-7.1f, 1.3f, -3.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("bedding");
	SetShaderColor(0.45f, 0.60f, 0.80f, 1.0f);

	m_basicMeshes->DrawBoxMesh();

	// pillow

	scaleXYZ = glm::vec3(0.9f, 0.25f, 1.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-8.9f, 1.675f, -3.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("bedding");
	SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);

	m_basicMeshes->DrawBoxMesh();

	// stool seat

	scaleXYZ = glm::vec3(0.9f, 0.2f, 0.9f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.1f, 0.75f, 2.75f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawCylinderMesh();

	// stool leg 1

	scaleXYZ = glm::vec3(0.15f, 0.8f, 0.15f);

	XrotationDegrees = 9.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = -9.0f;

	positionXYZ = glm::vec3(-9.6f, 0.1f, 2.3f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawCylinderMesh();

	// stool leg 2

	scaleXYZ = glm::vec3(0.15f, 0.8f, 0.15f);

	XrotationDegrees = 9.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 9.0f;

	positionXYZ = glm::vec3(-8.6f, 0.1f, 2.3f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawCylinderMesh();

	// stool leg 3

	scaleXYZ = glm::vec3(0.15f, 0.8f, 0.15f);

	XrotationDegrees = -9.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = -9.0f;

	positionXYZ = glm::vec3(-9.6f, 0.1f, 3.2f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawCylinderMesh();

	// stool leg 4

	scaleXYZ = glm::vec3(0.15f, 0.8f, 0.15f);

	XrotationDegrees = -9.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 9.0f;


	positionXYZ = glm::vec3(-8.6f, 0.1f, 3.2f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawCylinderMesh();

	// stool foot 1

	scaleXYZ = glm::vec3(0.15f, 0.15f, 0.15f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.6f, 0.1f, 2.3f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawSphereMesh();

	// stool foot 2

	scaleXYZ = glm::vec3(0.15f, 0.15f, 0.15f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-8.6f, 0.1f, 2.3f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawSphereMesh();

	// stool foot 3

	scaleXYZ = glm::vec3(0.15f, 0.15f, 0.15f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.6f, 0.1f, 3.2f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawSphereMesh();

	// stool foot 4

	scaleXYZ = glm::vec3(0.15f, 0.15f, 0.15f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-8.6f, 0.1f, 3.2f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawSphereMesh();

	// bedside table left side

	scaleXYZ = glm::vec3(1.5f, 2.6f, 0.3f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.7f, 0.5f, 1.3f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bedside table right side

	scaleXYZ = glm::vec3(1.5f, 2.6f, 0.3f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.7f, 0.5f, -1.3f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bedside table top

	scaleXYZ = glm::vec3(1.5f, 0.3f, 3.0f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.7f, 1.9f, 0.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bedside table top shelf (right below top)

	scaleXYZ = glm::vec3(1.5f, 0.3f, 2.87f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.7f, 1.7f, 0.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bedside table middle shelf

	scaleXYZ = glm::vec3(1.5f, 0.3f, 2.87f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.7f, 1.07f, 0.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bedside table bottom shelf

	scaleXYZ = glm::vec3(1.5f, 0.3f, 2.87f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.7f, 0.4f, 0.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bedside table green between shelves

	scaleXYZ = glm::vec3(1.4f, 1.5f, 2.87f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.7f, 1.05f, 0.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderColor(0.36f, 0.53f, 0.52f, 1.0f);

	m_basicMeshes->DrawBoxMesh();

	// bedside table upper handle

	scaleXYZ = glm::vec3(0.05f, 0.35f, 0.18f);

	XrotationDegrees = -11.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-8.94f, 1.6f, 0.02f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bedside table lower handle

	scaleXYZ = glm::vec3(0.05f, 0.35f, 0.18f);

	XrotationDegrees = 11.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-8.94f, 1.0f, 0.02f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// vase neck

	scaleXYZ = glm::vec3(0.09f, 0.5f, 0.09f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.7f, 2.4f, 0.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("glass");
	SetShaderColor(0.95f, 0.88f, 0.73f, 0.8f);

	m_basicMeshes->DrawCylinderMesh();

	// vase body

	scaleXYZ = glm::vec3(0.2f, 0.32f, 0.2f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.7f, 2.1f, 0.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("glass");
	SetShaderColor(0.95f, 0.88f, 0.73f, 0.8f);

	m_basicMeshes->DrawTaperedCylinderMesh();

	// vase bottom

	scaleXYZ = glm::vec3(0.2f, 0.32f, 0.2f);

	XrotationDegrees = 180.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-9.7f, 2.1f, 0.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("glass");
	SetShaderColor(0.95f, 0.88f, 0.73f, 0.8f);

	m_basicMeshes->DrawTaperedCylinderMesh();

	// bookshelf left side

	scaleXYZ = glm::vec3(0.2f, 2.0f, 1.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-4.3f, 0.6f, -4.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bookshelf right side

	scaleXYZ = glm::vec3(0.2f, 2.0f, 1.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(2.3f, 0.6f, -4.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bookshelf middle

	scaleXYZ = glm::vec3(0.2f, 2.0f, 1.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-1.0f, 0.6f, -4.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bookshelf top

	scaleXYZ = glm::vec3(7.2f, 0.2f, 1.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-1.0f, 1.7f, -4.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bookshelf middle shelf
	
	scaleXYZ = glm::vec3(6.5f, 0.18f, 1.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-1.0f, 0.84f, -4.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bookshelf bottom shelf

	scaleXYZ = glm::vec3(6.5f, 0.18f, 1.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-1.0f, 0.3f, -4.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bookshelf bottom blue

	scaleXYZ = glm::vec3(6.5f, 0.6f, 1.3f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-1.0f, 0.5f, -4.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderColor(0.40f, 0.55f, 0.90f, 1.0f);

	m_basicMeshes->DrawBoxMesh();

	// bookshelf handle 1

	scaleXYZ = glm::vec3(0.18f, 0.35f, 0.05f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = -11.0f;

	positionXYZ = glm::vec3(-3.6f, 0.77f, -3.75f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bookshelf handle 2

	scaleXYZ = glm::vec3(0.18f, 0.35f, 0.05f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 11.0f;

	positionXYZ = glm::vec3(-1.7f, 0.77f, -3.75f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bookshelf handle 3

	scaleXYZ = glm::vec3(0.18f, 0.35f, 0.05f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = -11.0f;

	positionXYZ = glm::vec3(-0.3f, 0.77f, -3.75f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// bookshelf handle 4

	scaleXYZ = glm::vec3(0.18f, 0.35f, 0.05f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 11.0f;

	positionXYZ = glm::vec3(1.5f, 0.77f, -3.75f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderMaterial("wood");
	SetShaderTexture("wood");

	m_basicMeshes->DrawBoxMesh();

	// left picture frame

		// top wooden border

		scaleXYZ = glm::vec3(1.4f, 0.09f, 0.12f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-3.5f, 2.75f, -4.5f);

		SetTransformations(
			scaleXYZ, 
			XrotationDegrees, 
			YrotationDegrees,
			ZrotationDegrees, 
			positionXYZ);


		SetShaderMaterial("wood");
		SetShaderTexture("wood");


		m_basicMeshes->DrawBoxMesh();

		// bottom wooden border

		positionXYZ = glm::vec3(-3.5f, 1.85f, -4.5f);

		SetTransformations(
			scaleXYZ, 
			XrotationDegrees, 
			YrotationDegrees,
			ZrotationDegrees, 
			positionXYZ);


		m_basicMeshes->DrawBoxMesh();

		// left wooden border

		scaleXYZ = glm::vec3(0.09f, 0.9f, 0.12f);

		positionXYZ = glm::vec3(-4.15f, 2.30f, -4.5f);

		SetTransformations(
			scaleXYZ, 
			XrotationDegrees, 
			YrotationDegrees,
			ZrotationDegrees, 
			positionXYZ);

		m_basicMeshes->DrawBoxMesh();

		// right wooden border

		positionXYZ = glm::vec3(-2.85f, 2.30f, -4.5f);

		SetTransformations(
			scaleXYZ, 
			XrotationDegrees, 
			YrotationDegrees,
			ZrotationDegrees, 
			positionXYZ);

		m_basicMeshes->DrawBoxMesh();

		// left frame glass

		scaleXYZ = glm::vec3(1.18f, 0.72f, 0.035f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-3.5f, 2.30f, -4.5f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("glass");
		SetShaderColor(0.95f, 0.78f, 0.93f, 0.5f);

		m_basicMeshes->DrawBoxMesh();

		// left frame stand
		
		scaleXYZ = glm::vec3(0.55f, 0.65f, 0.12f);

		XrotationDegrees = 25.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-3.5f, 2.15f, -4.77f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderTexture("wood");

		m_basicMeshes->DrawBoxMesh();

	// middle picture frame

		// op wooden border

		scaleXYZ = glm::vec3(0.55f, 0.09f, 0.12f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = -8.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-1.5f, 2.75f, -4.5f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderTexture("wood");

		m_basicMeshes->DrawBoxMesh();


		// bottom wooden border

		positionXYZ = glm::vec3(-1.5f, 1.85f, -4.5f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		m_basicMeshes->DrawBoxMesh();


		// left wooden border

		scaleXYZ = glm::vec3(0.09f, 0.9f, 0.12f);

		positionXYZ = glm::vec3(-1.75f, 2.30f, -4.5f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		m_basicMeshes->DrawBoxMesh();


		// right wooden border

		positionXYZ = glm::vec3(-1.25f, 2.30f, -4.5f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		m_basicMeshes->DrawBoxMesh();


		// middle frame glass

		scaleXYZ = glm::vec3(0.38f, 0.72f, 0.035f);

		positionXYZ = glm::vec3(-1.5f, 2.30f, -4.5f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("glass");
		SetShaderColor(0.95f, 0.78f, 0.93f, 0.5f);

		m_basicMeshes->DrawBoxMesh();


		// middle frame stand

		scaleXYZ = glm::vec3(0.35f, 0.65f, 0.12f);

		XrotationDegrees = 25.0f;
		YrotationDegrees = -8.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-1.5f, 2.15f, -4.77f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderTexture("wood");

		m_basicMeshes->DrawBoxMesh();
		
	// right picture frame

		// Top wooden border

		scaleXYZ = glm::vec3(1.4f, 0.09f, 0.12f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = -8.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(1.0f, 2.75f, -4.5f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderTexture("wood");

		m_basicMeshes->DrawBoxMesh();

		// bottom wooden border

		positionXYZ = glm::vec3(1.0f, 1.85f, -4.5f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		m_basicMeshes->DrawBoxMesh();

		// left wooden border

		scaleXYZ = glm::vec3(0.09f, 0.9f, 0.12f);

		positionXYZ = glm::vec3(0.35f, 2.30f, -4.5f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		m_basicMeshes->DrawBoxMesh();

		// right wooden border

		positionXYZ = glm::vec3(1.65f, 2.30f, -4.5f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		m_basicMeshes->DrawBoxMesh();

		// right frame glass

		scaleXYZ = glm::vec3(1.18f, 0.72f, 0.035f);

		positionXYZ = glm::vec3(1.0f, 2.30f, -4.5f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("glass");
		SetShaderColor(0.95f, 0.78f, 0.93f, 0.5f);

		m_basicMeshes->DrawBoxMesh();

		// right frame stand

		scaleXYZ = glm::vec3(0.55f, 0.65f, 0.12f);

		XrotationDegrees = 25.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(1.0f, 2.15f, -4.77f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderTexture("wood");

		m_basicMeshes->DrawBoxMesh();

	// sphere

		scaleXYZ = glm::vec3(0.3f, 0.3f, 0.3f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = -8.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-0.5f, 1.9f, -4.5f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderTexture("wood");

		m_basicMeshes->DrawSphereMesh();

		// book 1

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-4.0f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.40f, 0.55f, 0.90f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// book 2	

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-3.8f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.40f, 0.55f, 0.90f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// book 3


		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-3.6f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(1.0f, 0.5f, 0.0f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// book 4

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-3.4f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.0f, 1.0f, 0.0f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// horizontal thing 1

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 90.0f;

		positionXYZ = glm::vec3(-2.8f, 1.0f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.40f, 0.55f, 0.90f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// horizontal thing 2

		scaleXYZ = glm::vec3(0.15f, 0.5f, 0.4f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 90.0f;

		positionXYZ = glm::vec3(-2.8f, 1.15f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.40f, 0.55f, 0.90f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// horizontal thing 3


		scaleXYZ = glm::vec3(0.15f, 0.3f, 0.2f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 90.0f;

		positionXYZ = glm::vec3(-2.8f, 1.3f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.40f, 0.55f, 0.90f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// horizontal thing 4

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 90.0f;

		positionXYZ = glm::vec3(-1.9f, 1.0f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.40f, 0.55f, 0.90f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// horizontal thing 5

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 90.0f;

		positionXYZ = glm::vec3(-1.9f, 1.15f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 1

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-0.8f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.85f, 0.75f, 0.40f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 2

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-0.6f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.85f, 0.75f, 0.40f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 3

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-0.4f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.85f, 0.75f, 0.40f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 4

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(-0.2f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.40f, 0.55f, 0.90f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 5

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(0.0f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.40f, 0.55f, 0.90f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 6

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(0.2f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.40f, 0.55f, 0.90f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 7

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(0.4f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.35f, 0.50f, 0.35f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 8

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(0.6f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.35f, 0.50f, 0.35f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 9

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(0.8f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.45f, 0.12f, 0.14f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 10

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(1.0f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.45f, 0.12f, 0.14f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 11	

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(1.2f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.45f, 0.12f, 0.14f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 12	

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(1.4f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.85f, 0.75f, 0.40f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 13

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(1.6f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.85f, 0.75f, 0.40f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 14

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(1.8f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.40f, 0.55f, 0.90f, 1.0f);

		m_basicMeshes->DrawBoxMesh();

		// right book 15

		scaleXYZ = glm::vec3(0.15f, 0.6f, 0.6f);

		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		positionXYZ = glm::vec3(2.0f, 1.28f, -4.2f);

		SetTransformations(
			scaleXYZ,
			XrotationDegrees,
			YrotationDegrees,
			ZrotationDegrees,
			positionXYZ);

		SetShaderMaterial("wood");
		SetShaderColor(0.45f, 0.12f, 0.14f, 1.0f);

		m_basicMeshes->DrawBoxMesh();
	/****************************************************************/
}
