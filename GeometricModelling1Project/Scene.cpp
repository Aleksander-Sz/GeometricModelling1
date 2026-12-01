#include "Scene.h"

Scene::Scene(int windowWidth, int windowHeight)
{
	camera = Camera(windowWidth, windowHeight);
	shapes.push_back(ShapeTable::GetShapeID(&cursor));
	cursor.setShader(shaderTable.GetShader());
	centerOfGravityIndicator.setShader(shaderTable.GetShader());
    
	// Initialize shaders from ShaderTable

	shaderTable.currentRenderTarget = ShaderTable::RenderTarget::MAIN;
	shader = shaderTable.GetShader();
	tessellationShader = shaderTable.GetTessellationShader();
	surfaceC0TessellationShader = shaderTable.GetSurfaceC0TessellationShader();
	surfaceC2TessellationShader = shaderTable.GetSurfaceC2TessellationShader();
	gregoryShader = shaderTable.GetGregoryShader();
}
void Scene::LockXAxis()
{
    if (!grabEnabled && !rotatingEnabled)
        return;
    if (lockedAxis == X)
    {
        if (rotatingEnabled)
            return; // not allowing for unlocked movement in grab mode
        lockedAxis = NONE;
    }
    else
    {
        lockedAxis = X;
        movementAxis.SetAxis(X);
    }
}
void Scene::LockYAxis()
{
    if (!grabEnabled && !rotatingEnabled)
        return;
    if (lockedAxis == Y)
    {
        if (rotatingEnabled)
            return; // not allowing for unlocked movement in grab mode
        lockedAxis = NONE;
    }
    else
    {
        lockedAxis = Y;
        movementAxis.SetAxis(Y);
    }
}
void Scene::LockZAxis()
{
    if (!grabEnabled && !rotatingEnabled)
        return;
    if (lockedAxis == Z)
    {
        if (rotatingEnabled)
            return; // not allowing for unlocked movement in grab mode
        lockedAxis = NONE;
    }
    else
    {
        lockedAxis = Z;
        movementAxis.SetAxis(Z);
    }
}
void Scene::LockXYAxis()
{
    if (!grabEnabled)
        return;
    if (lockedAxis == notZ)
    {
        if (rotatingEnabled)
            return; // not allowing for unlocked movement in grab mode
        lockedAxis = NONE;
    }
    else
    {
        lockedAxis = notZ;
        movementAxis.SetAxis(notZ); // to be updated
    }
}
void Scene::LockXZAxis()
{
    if (!grabEnabled)
        return;
    if (lockedAxis == notY)
    {
        if (rotatingEnabled)
            return; // not allowing for unlocked movement in grab mode
        lockedAxis = NONE;
    }
    else
    {
        lockedAxis = notY;
        movementAxis.SetAxis(notY); // to be updated
    }
}
void Scene::LockYZAxis()
{
    if (!grabEnabled)
        return;
    if (lockedAxis == notX)
    {
        if (rotatingEnabled)
            return; // not allowing for unlocked movement in grab mode
        lockedAxis = NONE;
    }
    else
    {
        lockedAxis = notX;
        movementAxis.SetAxis(notX); // to be updated
    }
}
void Scene::toggleGrab()
{
    if (scalingEnabled || rotatingEnabled)
        return;
    lockedAxis = NONE;
	if (selectedShape != -1)
    {
        if(grabEnabled)
        {
            ConfirmObjectMovement();
		}
        else
        {
            grabMouseOrigin = aa::vec2(lastX, lastY);
			unlockedTranslationBackup = aa::vec3(0.0f);
        }
        grabEnabled = !grabEnabled;
    }
    else if (typeOfShapeCurrentlySelected == VIRTUAL_POINT_SELECTED)
    {
        if (grabEnabled)
        {
            ConfirmObjectMovement();
        }
        else
        {
            grabMouseOrigin = aa::vec2(lastX, lastY);
            unlockedTranslationBackup = aa::vec3(0.0f);
        }
        grabEnabled = !grabEnabled;
    }
}
void Scene::toggleScaling()
{
    if (grabEnabled || rotatingEnabled)
        return;
    lockedAxis = NONE;
    if (selectedShape != -1)
    {
        if (scalingEnabled)
        {
            ConfirmObjectMovement();
        }
        else
        {
            grabMouseOrigin = aa::vec2(lastX, lastY);
        }
        scalingEnabled = !scalingEnabled;
    }
}
void Scene::toggleRotating()
{
    if (grabEnabled || scalingEnabled)
        return;
    lockedAxis = Y;
    movementAxis = Axis(Y);
    if (selectedShape != -1)
    {
        if (rotatingEnabled)
        {
            ConfirmObjectMovement();
        }
        else
        {
            grabMouseOrigin = aa::vec2(lastX, lastY);
        }
        rotatingEnabled = !rotatingEnabled;
    }
}
void Scene::UpdateCursorPosition(double xpos, double ypos)
{
	cursor.UpdatePosition(camera, xpos, ypos, lockedAxis);
}
void Scene::LeftMouseClick()
{
    if(grabEnabled||scalingEnabled||rotatingEnabled)
    {
        ConfirmObjectMovement();
        rotatingEnabled = scalingEnabled = grabEnabled = false;
        lockedAxis = NONE;
	}
    else
    {
        Shape* previousShape = nullptr;
        if (!shiftPressed)
        {
            previousShape = ShapeTable::GetShapeByID(selectedShape);
            DeselectEverything(); // this will deselect all of the shapes
            typeOfShapeCurrentlySelected = NONE_SELECTED;
        }
        Shape* newSelectedShape = nullptr;
        //
        float minDistance = 1000.0f;
        int closestObject = 0;
        bool virtualPointIsClosest = false; // If the closest point is a virtual point belonging to a shape,
        // this variable will be set to true
        for (int i = 0; i < shapes.size(); i++)
        {
			// check distance from cursor to object position in screen space
            aa::vec2 objectPosition = ShapeTable::GetShapeByID(shapes[i])->getScreenSpacePosition(camera);
            float distance = aa::length(objectPosition - aa::vec2(lastX,lastY));
            if (distance < minDistance)
            {
                minDistance = distance;
                closestObject = i;
				virtualPointIsClosest = false;
            }

            // now we will deal with selecting virtual points
            IContainsVirtualPoints* shapeWithVirtualPoints = dynamic_cast<IContainsVirtualPoints*>(ShapeTable::GetShapeByID(shapes[i]));
            if (shapeWithVirtualPoints != nullptr)
            {
                distance = shapeWithVirtualPoints->LeftClick(camera, aa::vec2(lastX, lastY));
				if (distance < minDistance)
                {
                    minDistance = distance;
                    closestObject = i;
					virtualPointIsClosest = true;
                }
            }
        }
        bool isSelected = false;
        if (minDistance < 30.0f)
        {
            if (virtualPointIsClosest) // selection logic for virtual points
            {
                IContainsVirtualPoints* shapeWithVirtualPoints = dynamic_cast<IContainsVirtualPoints*>(ShapeTable::GetShapeByID(shapes[closestObject]));
                if (shapeWithVirtualPoints != nullptr)
                {
					shapeWithVirtualPoints->ConfirmSelection(shiftPressed);
                }
				typeOfShapeCurrentlySelected = VIRTUAL_POINT_SELECTED;
                // Now let's deselect all the real shapes
				DeselectEverything(false);
            }
            else // selection logic for shapes
            {
                isSelected = ShapeTable::GetShapeByID(shapes[closestObject])->Select();
                if (isSelected)
                {
                    newSelectedShape = ShapeTable::GetShapeByID(shapes[closestObject]);
                    typeOfShapeCurrentlySelected = SHAPE_SELECTED;
                    // now let's deselect all the virtual points
                    for (int i = 0; i < shapes.size(); i++)
                    {
                        IContainsVirtualPoints* shapeWithVirtualPoints = dynamic_cast<IContainsVirtualPoints*>(ShapeTable::GetShapeByID(shapes[i]));
                        if (shapeWithVirtualPoints != nullptr)
                        {
                            if (shapeWithVirtualPoints->containsSelectedVirtualPoints > 0)
                                shapeWithVirtualPoints->ConfirmSelection(false, true);
                        }
                    }
                }
            }
        }
        //
        if (!shiftPressed && previousShape == newSelectedShape)
            return;
        if (newSelectedShape != nullptr)
        {
            std::cout << newSelectedShape->Name() << "\n";
            if (selectedShape != -1)
            {
                ;//selectedShape->Select(true); // Deselect current shape
            }
            if(selectedShape==-1)
                selectedShape = ShapeTable::GetShapeID(newSelectedShape);
        }
        else
        {
            grabEnabled = false;
        }
    }
}
void Scene::DrawCursorOverlay()
{
    const float padding = 10.0f;

    ImGuiIO& io = ImGui::GetIO();
    ImVec2 windowPos, windowPosPivot;

    // Position at bottom-right
    windowPos.x = io.DisplaySize.x - padding;
    windowPos.y = io.DisplaySize.y - padding;
    windowPosPivot.x = 1.0f;
    windowPosPivot.y = 1.0f;

    ImGui::SetNextWindowPos(windowPos, ImGuiCond_Always, windowPosPivot);
    ImGui::SetNextWindowBgAlpha(0.35f); // Transparent background (optional)

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoDecoration |
        //ImGuiWindowFlags_NoDocking |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoNav;

    ImGui::Begin("CursorOverlay", nullptr, flags);

    //show object position in grab mode
    if (grabEnabled&&typeOfShapeCurrentlySelected==SHAPE_SELECTED)
    {
        ImGui::Text("Object Position:");
        aa::vec3 objectPosition = ShapeTable::GetShapeByID(selectedShape)->getPosition(); // TODO correct this
        if(numberOfSelectedShapes>1)
            objectPosition = centerOfGravityIndicator.getPosition();
        ImGui::Text("X: %.2f", objectPosition.x);
        ImGui::Text("Y: %.2f", objectPosition.y);
        ImGui::Text("Z: %.2f", objectPosition.z);
    }

	ImGui::Text("2D Position:");
    ImGui::Text("X: %.1f", lastX);
    ImGui::Text("Y: %.1f", lastY);
    ImGui::Separator();
	ImGui::Text("3D Cursor:");
    ImGui::Text("Position:");
	aa::vec3 cursorPos3D = cursor.getPosition();
	ImGui::Text("X: %.2f", cursorPos3D.x);
	ImGui::Text("Y: %.2f", cursorPos3D.y);
	ImGui::Text("Z: %.2f", cursorPos3D.z);
    ImGui::Text("Screen Pos:");
    aa::vec2 cursorPos2D = cursor.getScreenSpacePosition(camera);
    ImGui::Text("X: %.2f", cursorPos2D.x);
    ImGui::Text("Y: %.2f", cursorPos2D.y);
    ImGui::End();
}
void Scene::MoveSelectedObjects(aa::vec3 translation)
{
    unlockedTranslationBackup = translation;
    float xLockFactor = 0.0f;
    float yLockFactor = 0.0f;
    float zLockFactor = 0.0f;
    if (lockedAxis==X)
        xLockFactor = 1.0f;
    else if (lockedAxis==Y)
        yLockFactor = 1.0f;
    else if (lockedAxis==Z)
        zLockFactor = 1.0f;
    else if (lockedAxis == notX)
    {
        yLockFactor = 1.0f;
        zLockFactor = 1.0f;
    }
    else if (lockedAxis == notY)
    {
        xLockFactor = 1.0f;
        zLockFactor = 1.0f;
    }
    else if (lockedAxis == notZ)
    {
        xLockFactor = 1.0f;
        yLockFactor = 1.0f;
    }
    else
    {
        xLockFactor = 1.0f;
        yLockFactor = 1.0f;
        zLockFactor = 1.0f;
    }
    translation.x *= xLockFactor;
    translation.y *= yLockFactor;
    translation.z *= zLockFactor;
    if (typeOfShapeCurrentlySelected == SHAPE_SELECTED)
    {
        for (int shapeID : shapes) // real shapes selected
        {
            if (ShapeTable::GetShapeByID(shapeID)->isSelected())
            {
                translation = (inverseSceneMatrix * aa::vec4(translation, 1.0f)).xyz;
                ShapeTable::GetShapeByID(shapeID)->Translate(translation);
            }
        }
    }
    else // Virtual points selected
    {
        for (int shapeID : shapes) // real shapes selected
        {
			IContainsVirtualPoints* shapeWithVirtualPoints = dynamic_cast<IContainsVirtualPoints*>(ShapeTable::GetShapeByID(shapeID));
            if (shapeWithVirtualPoints!=nullptr&&shapeWithVirtualPoints->containsSelectedVirtualPoints > 0)
            {
                translation = (inverseSceneMatrix * aa::vec4(translation, 1.0f)).xyz;
                shapeWithVirtualPoints->VirtualPointsTranslate(translation);
            }
        }
    }
}
void Scene::ScaleSelectedObjects(float factor)
{
    aa::vec3 scaling = aa::vec3(factor, factor, factor);
    for (int i = 1; i < shapes.size(); i++)
    {
        if (ShapeTable::GetShapeByID(shapes[i])->isSelected())
        {
            scaling = (inverseSceneMatrix * aa::vec4(scaling, 1.0f)).xyz;
            if(transformAroundCursor)
                ShapeTable::GetShapeByID(shapes[i])->Scale(scaling, cursor.getPosition());
            else
                ShapeTable::GetShapeByID(shapes[i])->Scale(scaling, currentTranslationOrigin);
        }
    }
}
void Scene::RotateSelectedObjects(float angle, aa::Axis axis)
{
    for (int i = 1; i < shapes.size(); i++)
    {
        if (ShapeTable::GetShapeByID(shapes[i])->isSelected())
        {
            if (transformAroundCursor)
                ShapeTable::GetShapeByID(shapes[i])->Rotate(angle, axis, cursor.getPosition());
            else
                ShapeTable::GetShapeByID(shapes[i])->Rotate(angle, axis, currentTranslationOrigin);
        }
    }
}
void Scene::CancellObjectMovement()
{
    for (int shapeID : shapes)
    {
        if (ShapeTable::GetShapeByID(shapeID)->isSelected())
        {
            ShapeTable::GetShapeByID(shapeID)->CancelTransformations();
        }
        // now let's check if the object has selected virtual points
        IContainsVirtualPoints* shapeWithVirtualPoints = dynamic_cast<IContainsVirtualPoints*>(ShapeTable::GetShapeByID(shapeID));
        if (shapeWithVirtualPoints != nullptr && shapeWithVirtualPoints->containsSelectedVirtualPoints > 0)
        {
            shapeWithVirtualPoints->VirtualPointsCancelTransformations();
        }
    }
}
void Scene::ConfirmObjectMovement()
{
    for (int shapeID : shapes)
    {
        if (ShapeTable::GetShapeByID(shapeID)->isSelected())
        {
            ShapeTable::GetShapeByID(shapeID)->ConfirmTransformations();
        }
        // now let's check if the object has selected virtual points
		IContainsVirtualPoints* shapeWithVirtualPoints = dynamic_cast<IContainsVirtualPoints*>(ShapeTable::GetShapeByID(shapeID));
		if (shapeWithVirtualPoints != nullptr && shapeWithVirtualPoints->containsSelectedVirtualPoints > 0)
        {
			shapeWithVirtualPoints->VirtualPointsConfirmTransformations();
        }
    }
}
void Scene::DeselectEverything(bool includingVirtualPoints)
{
    selectedShape = -1;
    for (int i = 0; i < shapes.size(); i++)
    {
        ShapeTable::GetShapeByID(shapes[i])->Select(true);
        if (includingVirtualPoints)
        {
            IContainsVirtualPoints* shapeWithVirtualPoints = dynamic_cast<IContainsVirtualPoints*>(ShapeTable::GetShapeByID(shapes[i]));
            if (shapeWithVirtualPoints != nullptr)
            {
                if (shapeWithVirtualPoints->containsSelectedVirtualPoints > 0)
                    shapeWithVirtualPoints->ConfirmSelection(false, true);
            }
        }
    }
}
void Scene::DeleteSelectedObjects()
{
    selectedShape = -1;
    typeOfShapeCurrentlySelected = NONE_SELECTED;
    for (int i = 1; i < shapes.size(); i++)
    {
        if (ShapeTable::GetShapeByID(shapes[i])->isSelected())
        {
            ShapeTable::GetShapeByID(shapes[i])->MarkForDeletion();
        }
    }
    RemoveMarkedObjects();
}
void Scene::MergeSelectedPoints()
{
    std::vector<int> pointsToBeMerged;
    for (int i = 1; i < shapes.size(); i++)
    {
        Point* point = ShapeTable::GetPointByID(shapes[i]);
        if (point != nullptr)
        {
            if (point->isSelected())
            {
                pointsToBeMerged.push_back(shapes[i]);
                // If this is at least the second point, we will remove its id from the scene shapes
                if (pointsToBeMerged.size() > 1)
                {
                    shapes.erase(shapes.begin() + i);
                    i--;
                }
            }
        }
    }
    if (pointsToBeMerged.size() < 2)
        return; // nothing to merge
    ShapeTable::MergeShapes(pointsToBeMerged);
}
void Scene::StartBoxSelect(aa::vec2 location)
{
    boxSelectOrigin = location;
    boxSelectActive = true;
}
void Scene::EndBoxSelect(aa::vec2 location)
{
    DeselectEverything();
    boxSelectActive = false;
    int leftBoundry     = std::min(boxSelectOrigin.x, location.x);
    int rightBoundry    = std::max(boxSelectOrigin.x, location.x);
    int topBoundry      = std::max(boxSelectOrigin.y, location.y);
    int bottomBoundry   = std::min(boxSelectOrigin.y, location.y);
    for (int i = 1; i < shapes.size(); i++)
    {
        aa::vec2 shapeLocation = ShapeTable::GetShapeByID(shapes[i])->getScreenSpacePosition(camera);
        if (shapeLocation.x >= leftBoundry && shapeLocation.x <= rightBoundry && shapeLocation.y >= bottomBoundry && shapeLocation.y <= topBoundry)
        {
            ShapeTable::GetShapeByID(shapes[i])->Select();
            selectedShape = shapes[i];
        }
    }
}
aa::vec2 Scene::getTransformationCenterScreenSpacePosition()
{
    // clip space transform
    aa::vec4 clipSpacePos = camera.projection() * camera.view() * aa::vec4(currentTranslationOrigin, 1.0f);
    // Perspective Division
    if (clipSpacePos.w != 0.0f) {
        aa::vec3 ndc = clipSpacePos.xyz / clipSpacePos.w;

        float screenX = ((ndc.x + 1.0f) / 2.0f) * camera.windowWidth;
        float screenY = ((1.0f - ndc.y) / 2.0f) * camera.windowHeight;

        return aa::vec2(screenX, screenY);
    }

    return aa::vec2(-1.0f);
}
void Scene::DrawScene(GLFWwindow* window)
{
    //glDisable(GL_DEPTH_TEST); // temporary, might work, but I don't know
    //int w, h;
    //glfwGetFramebufferSize(window, &w, &h);
    //glViewport(0, 0, w, h);
    //glBindFramebuffer(GL_FRAMEBUFFER, 0);

    shader.use();
    shader.setMat4("view", camera.view());
    shader.setInt("useHeight", 0);

    tessellationShader.use();
	tessellationShader.setMat4("view", camera.view());
    tessellationShader.setVec2("viewportSize", aa::vec2((float)camera.windowWidth, (float)camera.windowHeight));
    surfaceC0TessellationShader.use();
    surfaceC0TessellationShader.setMat4("view", camera.view());
    surfaceC0TessellationShader.setVec2("viewportSize", aa::vec2((float)camera.windowWidth, (float)camera.windowHeight));
    surfaceC2TessellationShader.use();
    surfaceC2TessellationShader.setMat4("view", camera.view());
    surfaceC2TessellationShader.setVec2("viewportSize", aa::vec2((float)camera.windowWidth, (float)camera.windowHeight));
    gregoryShader.use();
    gregoryShader.setMat4("view", camera.view());
    gregoryShader.setVec2("viewportSize", aa::vec2((float)camera.windowWidth, (float)camera.windowHeight));
    
    shader.use();
    shader.setMat4("projection", camera.projection());

	tessellationShader.use();
	tessellationShader.setMat4("projection", camera.projection());
	surfaceC0TessellationShader.use();
	surfaceC0TessellationShader.setMat4("projection", camera.projection());
	surfaceC2TessellationShader.use();
	surfaceC2TessellationShader.setMat4("projection", camera.projection());
    gregoryShader.use();
    gregoryShader.setMat4("projection", camera.projection());
    
	shader.use();
	sceneMatrix = aa::scale(sceneScale);
	inverseSceneMatrix = aa::scale(aa::vec3(1.0f / sceneScale.x, 1.0f / sceneScale.y, 1.0f / sceneScale.z));
	shader.setMat4("scene", sceneMatrix);

	tessellationShader.use();
	tessellationShader.setMat4("scene", sceneMatrix);
	// ensure sampler uniforms have known bindings so RenderDoc shows them
	tessellationShader.setInt("clip", 0);
	tessellationShader.setInt("clipTex", 0);
	surfaceC0TessellationShader.use();
	surfaceC0TessellationShader.setMat4("scene", sceneMatrix);
	// ensure sampler uniforms have known bindings so RenderDoc shows them
	surfaceC0TessellationShader.setInt("clip", 0);
	surfaceC0TessellationShader.setInt("clipTex", 0);
	surfaceC2TessellationShader.use();
	surfaceC2TessellationShader.setMat4("scene", sceneMatrix);
	// ensure sampler uniforms have known bindings so RenderDoc shows them
	surfaceC2TessellationShader.setInt("clip", 0);
	surfaceC2TessellationShader.setInt("clipTex", 0);
	gregoryShader.use();
	gregoryShader.setMat4("scene", sceneMatrix);
	gregoryShader.setInt("clip", 0);
	gregoryShader.setInt("clipTex", 0);

	shader.use();

    glDepthMask(GL_FALSE);
    grid.Draw(camera, 'R');
    glDepthMask(GL_TRUE);
    for (int i = 1; i < shapes.size(); i++)
    {
        shader.use();
        shader.setInt("clip", 0);
        tessellationShader.use();
        tessellationShader.setInt("clip", 0);
        ShapeTable::GetShapeByID(shapes[i])->Draw();
    }
    shader.use();
    shader.setInt("clip", 0);
    tessellationShader.use();
    tessellationShader.setInt("clip", 0);
    cursor.Draw();
    if ((grabEnabled || rotatingEnabled) && (lockedAxis!=NONE))
    {
        if(grabEnabled)
            movementAxis.Draw(shader, currentTranslationOrigin, 'R');
        else
        {
            if (transformAroundCursor)
                movementAxis.Draw(shader, cursor.getPosition(), 'R');
            else
                movementAxis.Draw(shader, currentTranslationOrigin, 'R');
        }
    }

    //Multiple Selection Center Of Gravity
    if (!grabEnabled && !scalingEnabled && !rotatingEnabled)
    {
        numberOfSelectedShapes = 0;
        aa::vec3 centerOfMass = aa::vec3(0.0f, 0.0f, 0.0f);
        if (typeOfShapeCurrentlySelected == VIRTUAL_POINT_SELECTED)
        {
			for (int i = 0; i < shapes.size(); i++)
            {
                IContainsVirtualPoints* shapeWithVirtualPoints = dynamic_cast<IContainsVirtualPoints*>(ShapeTable::GetShapeByID(shapes[i]));
                if (shapeWithVirtualPoints != nullptr && shapeWithVirtualPoints->containsSelectedVirtualPoints > 0)
                {
                    currentTranslationOrigin = shapeWithVirtualPoints->GetVirtualPointsPosition();
                }
            }
        }
        else if (typeOfShapeCurrentlySelected == SHAPE_SELECTED)
        {
            for (int i = 1; i < shapes.size(); i++)
            {
                if (ShapeTable::GetShapeByID(shapes[i])->isSelected())
                {
                    numberOfSelectedShapes++;
                    centerOfMass += ShapeTable::GetShapeByID(shapes[i])->getPosition();
                }
            }
            if (numberOfSelectedShapes > 0)
            {
                currentTranslationOrigin = centerOfMass / numberOfSelectedShapes;
                if (numberOfSelectedShapes > 1)
                {
                    centerOfGravityIndicator.Draw(currentTranslationOrigin);
                }
            }
        }
        else
        {
            currentTranslationOrigin = cursor.getPosition();
        }
    }

    //Box Select
    if (boxSelectActive)
    {
        aa::vec2 tl(boxSelectOrigin.x / camera.windowWidth * 2.0f - 1.0f, boxSelectOrigin.y / camera.windowHeight * -2.0f + 1.0f);
        aa::vec2 br(lastX / camera.windowWidth * 2.0f - 1.0f, lastY / camera.windowHeight * -2.0f + 1.0f);
        boxSelect.Draw(tl, br);
    }
}

void Scene::RemoveMarkedObjects()
{
    for (int i = 1; i < shapes.size(); i++)
    {
        IDependentOnOtherShapes* objectPointer = (ShapeTable::GetShapeWithVirtualPointsByID(shapes[i]));
        if (objectPointer != nullptr)
        {
            objectPointer->RemoveDeletedPoints();
        }
    }
    for (int i = 1; i < shapes.size(); i++)
    {
        if (ShapeTable::GetShapeByID(shapes[i])->isMarkedForDeletion())
        {
            ShapeTable::RemoveShape(shapes[i]);
            shapes.erase(shapes.begin() + i);
            i--;
        }
    }
}

void Scene::AddShape()
{
    bool wasAShapeAdded = true;
	bool isADerivedShape = false;
    switch (currentItemSelectedForAdding)
    {
	case 0: // Torus
    {
		Torus* newTorus = new Torus(1.0f, 0.3f, 50, 50);
		shapes.push_back(ShapeTable::AddShape(newTorus));
    }
        break;
	case 1: // Ellipsoid
    {
        std::cout << "This option has been locked, as it is out of the scope of MKMG.\n";
        break;
		Ellipsoid* newEllipsoid = new Ellipsoid(1.0f, 1.2f, 0.8f, 50);
        shapes.push_back(ShapeTable::AddShape(newEllipsoid));
        break;

    }
    case 2: // Point
    {
        Line* selectedLine = nullptr;
        int selectedLinesCount = 0;
        for (int i = 1; i < shapes.size(); i++)
        {
            Line* current = ShapeTable::GetLineByID(shapes[i]);
            if (current && current->isSelected())
            {
                selectedLinesCount++;
                selectedLine = current; // store the correct one
            }
        }
        Point* newPoint = new Point(aa::vec3(0.0f, 0.0f, 0.0f));
        int newPointID = ShapeTable::AddShape(newPoint);
		shapes.push_back(newPointID);
        if (selectedLinesCount == 1)
        {
            selectedLine->AddPoint(newPointID);
        }
    }
    break;
	case 3: // Line
    {
        std::vector<int> selectedPoints;
        for (int i = 1; i < shapes.size(); i++)
        {
            Point* pointer;
            if (pointer = ShapeTable::GetPointByID(shapes[i]))
            {
                if (pointer->isSelected())
                    selectedPoints.push_back(shapes[i]);
            }
        }
		Line* newLine = new Line(selectedPoints);
        shapes.push_back(ShapeTable::AddShape(newLine));
        isADerivedShape = true;
    }
    break;
	case 4: // Bezier Curve C0
    {
        std::vector<int> selectedPoints;
        for (int i = 1; i < shapes.size(); i++)
        {
            Point* pointer;
            if (pointer = ShapeTable::GetPointByID(shapes[i]))
            {
                if (pointer->isSelected())
                    selectedPoints.push_back(shapes[i]);
            }
        }
        BezierCurveC0* newCurve = new BezierCurveC0(selectedPoints);
		shapes.push_back(ShapeTable::AddShape(newCurve));
        newCurve->setTessellationShader(tessellationShader);
        isADerivedShape = true;
    }
    break;
    case 5: // Bezier Curve C1
    {
        std::vector<int> selectedPoints;
        for (int i = 1; i < shapes.size(); i++)
        {
            Point* pointer;
            if (pointer = ShapeTable::GetPointByID(shapes[i]))
            {
                if (pointer->isSelected())
                    selectedPoints.push_back(shapes[i]);
            }
        }
        BezierCurveC1* newCurve = new BezierCurveC1(selectedPoints);
		shapes.push_back(ShapeTable::AddShape(newCurve));
        newCurve->setTessellationShader(tessellationShader);
        isADerivedShape = true;
    }
    break;
    case 6: // Bezier Curve C2
    {
        std::vector<int> selectedPoints;
        for (int i = 1; i < shapes.size(); i++)
        {
            Point* pointer;
            if (pointer = ShapeTable::GetPointByID(shapes[i]))
            {
                if (pointer->isSelected())
                    selectedPoints.push_back(shapes[i]);
            }
        }
        BezierCurveC2* newCurve = new BezierCurveC2(selectedPoints);
        shapes.push_back(ShapeTable::AddShape(newCurve));
        newCurve->setTessellationShader(tessellationShader);
        isADerivedShape = true;
    }
    break;
    case 7: // Interpolating Curve
    {
        std::vector<int> selectedPoints;
        for (int i = 1; i < shapes.size(); i++)
        {
            Point* pointer;
            if (pointer = ShapeTable::GetPointByID(shapes[i]))
            {
                if (pointer->isSelected())
                    selectedPoints.push_back(shapes[i]);
            }
        }
        InterpolatingCurve* newCurve = new InterpolatingCurve(selectedPoints);
        shapes.push_back(ShapeTable::AddShape(newCurve));
        newCurve->setTessellationShader(tessellationShader);
        isADerivedShape = true;
    }
    break;
	case 8: // Bezier Surface
    {
		ImGui::OpenPopup("Surface Size");
        BezierSurface* newSurface = new BezierSurface(aa::vec3(cursor.getPosition()), newSurfaceN, newSurfaceM, newSurfaceU, newSurfaceV, (currentSurfaceContinuitySelectedForAdding == 1), (currentSurfaceShapeSelectedForAdding == 1));
        for (size_t i = 0; i < newSurface->controlPoints.size(); i++)
        {
            for (size_t j = 0; j < newSurface->controlPoints[i].size(); j++)
            {
                shapes.push_back(newSurface->controlPoints[i][j]);
                ShapeTable::GetShapeByID(shapes[shapes.size() - 1])->setShader(shader);
            }
        }
        shapes.push_back(ShapeTable::AddShape(newSurface));
		if (currentSurfaceContinuitySelectedForAdding == 0)
            newSurface->setTessellationShader(surfaceC0TessellationShader);
        else
            newSurface->setTessellationShader(surfaceC2TessellationShader);
		isADerivedShape = true;
    }
    break;
    case 9: // Gregory Patch
    {
        // First, I need to identify the hole and get its boundary points
        std::vector<BezierSurface*> selectedSurfaces;
        for (int i = 1; i < shapes.size(); i++)
        {
            BezierSurface* pointer;
            if (pointer = dynamic_cast<BezierSurface*>(ShapeTable::GetShapeByID(shapes[i])))
            {
                if (pointer->isSelected())
                    selectedSurfaces.push_back(pointer);
            }
        }
        if (selectedSurfaces.size() == 0)
			break; // no surfaces selected, can't create a patch
        // Now I will extract all edges from the selected surfaces
		std::vector<SurfaceEdge> allEdges;
        for (size_t i = 0; i < selectedSurfaces.size(); i++)
        {
			std::vector<SurfaceEdge> newEdges = selectedSurfaces[i]->GetBoundaryEdges();
            allEdges.insert(allEdges.end(), newEdges.begin(), newEdges.end());
        }
        std::unordered_map<EdgeKey, std::vector<SurfaceEdge*>, EdgeKeyHash> edgeMap;
		for (SurfaceEdge& edge : allEdges)
		{
			EdgeKey key(edge.boundary[0], edge.boundary[3]);
			edgeMap[key].push_back(&edge);
		}

        // looking for boundary edges now
        std::vector<SurfaceEdge*> boundaryEdges;
        for (auto& [key, edges] : edgeMap)
        {
            if (edges[0]->end() == edges[0]->start())
                continue;
            if (edges.size() == 1)
            {
                // Boundary edge
				boundaryEdges.push_back(edges[0]);
            }
            else if (edges.size() == 2)
            {
                // Interior edge
            }
            else
            {
                // Topology error
            }
        }
        std::cout << "Boundary Edges:\n";
        for (size_t i = 0; i < boundaryEdges.size(); i++)
        {
            std::cout << "first vertex: " << boundaryEdges[i]->start() << ", last vertex: " << boundaryEdges[i]->end() << "\n";
        }
        std::unordered_map<Point*, std::vector<SurfaceEdge*> > vertexToEdges;

        for (SurfaceEdge* edge : boundaryEdges)
        {
            vertexToEdges[edge->start()].push_back(edge);
            vertexToEdges[edge->end()].push_back(edge);
        }

        // Build adjacency
        std::unordered_map<Point*, std::vector<Point*>> adjacency;
        std::unordered_map<EdgeKey, SurfaceEdge*, EdgeKeyHash> edgeLookup;
        for (SurfaceEdge* edge : boundaryEdges)
        {
            Point* a = edge->start();
            Point* b = edge->end();

            adjacency[a].push_back(b);
            adjacency[b].push_back(a);

            edgeLookup[EdgeKey(a, b)] = edge;
        }


        std::set<std::array<int, 3>> triangles;

        for (auto& [A, neighbors] : adjacency)
        {
            for (size_t i = 0; i < neighbors.size(); ++i)
            {
                Point* B = neighbors[i];

                for (size_t j = i + 1; j < neighbors.size(); ++j)
                {
                    Point* C = neighbors[j];

                    bool BCconnected =
                        std::find(
                            adjacency[B].begin(),
                            adjacency[B].end(),
                            C)
                        != adjacency[B].end();

                    if (!BCconnected)
                        continue;

                    std::array<int, 3> tri =
                    {
                        ShapeTable::GetShapeID(A),
                        ShapeTable::GetShapeID(B),
                        ShapeTable::GetShapeID(C)
                    };

                    std::sort(tri.begin(), tri.end());

                    triangles.insert(tri);
                }
            }
        }

        if (triangles.empty())
            break;

        for (auto iterator = triangles.begin(); iterator != triangles.end(); iterator++)
        {

            auto tri = *iterator;

            Point* A = ShapeTable::GetPointByID(tri[0]);
            Point* B = ShapeTable::GetPointByID(tri[1]);
            Point* C = ShapeTable::GetPointByID(tri[2]);

            bool AB = edgeLookup.count(EdgeKey(A, B)) > 0;
            bool AC = edgeLookup.count(EdgeKey(A, C)) > 0;
            bool BC = edgeLookup.count(EdgeKey(B, C)) > 0;

            std::vector<Point*> cycleVertices;

            if (AB && BC)
            {
                cycleVertices = { A, B, C };
            }
            else if (AC && BC)
            {
                cycleVertices = { A, C, B };
            }
            else
            {
                // topology error
                break;
            }

            std::vector<SurfaceEdge*> cycleEdges;

            for (size_t i = 0; i < 3; i++)
            {
                Point* v0 = cycleVertices[i];
                Point* v1 = cycleVertices[(i + 1) % 3];

                auto it = edgeLookup.find(EdgeKey(v0, v1));

                if (it == edgeLookup.end())
                {
                    // topology error
                    cycleEdges.clear();
                    break;
                }

                cycleEdges.push_back(it->second);
            }

            if (cycleEdges.size() != 3)
                break;
            std::vector<int> patchBasePointsOuter;
            std::vector<int> patchBasePointsInner;

            for (size_t i = 0; i < 3; i++)
            {
                SurfaceEdge* edge = cycleEdges[i];

                Point* startVertex = cycleVertices[i];

                bool forward =
                    (edge->boundary[0] == startVertex);

                if (forward)
                {
                    for (int k = 0; k < 4; k++)
                    {
                        patchBasePointsOuter.push_back(
                            ShapeTable::GetShapeID(edge->boundary[k]));

                        patchBasePointsInner.push_back(
                            ShapeTable::GetShapeID(edge->interior[k]));
                    }
                }
                else
                {
                    for (int k = 3; k >= 0; k--)
                    {
                        patchBasePointsOuter.push_back(
                            ShapeTable::GetShapeID(edge->boundary[k]));

                        patchBasePointsInner.push_back(
                            ShapeTable::GetShapeID(edge->interior[k]));
                    }
                }
            }

            // adding the shape
            GregoryPatch* newGregoryPatch = new GregoryPatch(patchBasePointsOuter, patchBasePointsInner);
            shapes.push_back(ShapeTable::AddShape(newGregoryPatch));
            newGregoryPatch->setGregoryShader(gregoryShader);
            newGregoryPatch->setShader(shader);
        }
        isADerivedShape = true;
    }
    break;
    case 10: // Intersection Curve
    {
        // First, I need to identify the selected surfaces
        std::vector<ISurface*> selectedSurfaces;
        for (int i = 1; i < shapes.size(); i++)
        {
            Shape* pointer1 = ShapeTable::GetShapeByID(shapes[i]);
            if (pointer1->isSelected())
            {
                ISurface* pointer2 = dynamic_cast<ISurface*>(pointer1);
                if (pointer2 != nullptr)
                    selectedSurfaces.push_back(pointer2);
            }
        }
        if (selectedSurfaces.size() <= 0)
            break; // no surfaces selected, can't create an intersection
        Intersection* newIntersection;
        Camera* cameraT= nullptr;
        aa::vec2 posT;
        if (useCursorForIntersectionAdding)
        {
            cameraT = &camera;
            posT = cursor.getScreenSpacePosition(camera);
        }
        if (selectedSurfaces.size() == 1)
        {
            // Self intersection
            newIntersection = new Intersection(selectedSurfaces[0], selectedSurfaces[0], cameraT, posT);
        }
        else
        {
            // Intersection between two shapes
            newIntersection = new Intersection(selectedSurfaces[0], selectedSurfaces[1], cameraT, posT);
        }
        shapes.push_back(ShapeTable::AddShape(newIntersection));
        newIntersection->setTessellationShader(tessellationShader);
        isADerivedShape = true;
    }
    break;
    default:
        std::cerr << "Shape not implemented yet.\n";
        wasAShapeAdded = false;
        break;
    }
    ShapeTable::GetShapeByID(shapes[shapes.size() - 1])->setShader(shader);
    if (wasAShapeAdded&&(!isADerivedShape))
    {
        ShapeTable::GetShapeByID(shapes[shapes.size() - 1])->TranslateAndConfirm(cursor.getPosition());
    }
    // Debug code
#ifdef DEBUG_SURFACES
    ISurface* surfacePointer;
    if (surfacePointer = dynamic_cast<ISurface*>(ShapeTable::GetShapeByID(shapes[shapes.size() - 1])))
    {
        DerivativePreview* dp = new DerivativePreview(surfacePointer);
        shapes.push_back(ShapeTable::AddShape(dp));
        dp->setShader(shader);
    }
#endif
}

Point* Scene::OtherVertex(SurfaceEdge* e, Point* V)
{
    if (e->start() == V)
        return e->end();
    else
        return e->start();
}

std::vector<SurfaceEdge*> Scene::GetCandidateEdges(Point* V, SurfaceEdge* incoming,
    std::unordered_map<Point*, std::vector<SurfaceEdge*>>& vertexToEdges)
{
    std::vector<SurfaceEdge*> result;

    auto it = vertexToEdges.find(V);
    if (it == vertexToEdges.end())
        return result;

    for (SurfaceEdge* e : it->second)
    {
        if (e != incoming)
            result.push_back(e);
    }

    return result;
}

void Scene::LoadFile(const char* filename)
{
	std::vector<int> loadedShapes = Parser::LoadScene(filename);
    for (size_t i = 0; i < loadedShapes.size(); i++)
    {
        Shape* comingShape = ShapeTable::GetShapeByID(loadedShapes[i]);
        comingShape->setShader(shader);
		BezierCurveC0* curveC0Pointer = dynamic_cast<BezierCurveC0*>(comingShape);
		if (curveC0Pointer != nullptr)
		{
			curveC0Pointer->setTessellationShader(tessellationShader);
		}
		BezierSurface* surfacePointer = dynamic_cast<BezierSurface*>(comingShape);
		if (surfacePointer != nullptr)
		{
			if (surfacePointer->isC2)
				surfacePointer->setTessellationShader(surfaceC2TessellationShader);
			else
				surfacePointer->setTessellationShader(surfaceC0TessellationShader);
		}
    }
	shapes.insert(shapes.end(), loadedShapes.begin(), loadedShapes.end());
}

void Scene::SaveFile(const char* filename)
{
    Parser::SaveScene(filename, shapes);
}

std::vector<float> Scene::RenderHeightMap(float _x, float _z, unsigned int _resolutionX, unsigned int _resolutionZ, aa::vec3 _offset)
{
    if (_resolutionX == 0 || _resolutionZ == 0)
        throw std::invalid_argument("Height map resolution cannot be zero.");

    _resolutionX++;
    _resolutionZ++;

    // 1. Define the sampling area

    float minX = _offset.x;
    float maxX = _x + _offset.x;

    float minZ = _offset.z;
    float maxZ = _z + _offset.z;

    float minY = 0.0f;
    float maxY = 100.0f;

    float width = maxX - minX;
    float depth = maxZ - minZ;

    float dx = width / static_cast<float>(_resolutionX);
    float dz = depth / static_cast<float>(_resolutionZ);

    float centerX = (minX + maxX) * 0.5f;
    float centerZ = (minZ + maxZ) * 0.5f;

    // Camera is positioned above the highest possible geometry.
    float margin = 10.0f;
    float cameraY = maxY + margin;

    float nearPlane = 0.1f;
    float farPlane = cameraY - minY + margin;

    // 2. Construct a top-down view matrix

    // Camera looks along negative Y.
    // Screen right corresponds to positive X.
    // Screen up corresponds to negative Z.

    aa::vec3 eye(centerX, cameraY, centerZ);
    aa::vec3 target(centerX, 0.0f, centerZ);
    aa::vec3 up(0.0f, 0.0f, -1.0f);

    aa::mat4 view = aa::lookAt(eye, target, up);

    // Extend the orthographic bounds by half a pixel.
    // This places sample centers at the centers of the grid cells.
    aa::mat4 projection = aa::ortho(
        -width * 0.5f - dx * 0.5f,
        width * 0.5f + dx * 0.5f,
        -depth * 0.5f - dz * 0.5f,
        depth * 0.5f + dz * 0.5f,
        nearPlane,
        farPlane
    );

    // 3. Create framebuffer

    GLint previousFramebuffer;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFramebuffer);

    GLuint framebuffer;
    GLuint depthBuffer;

    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);

    glGenRenderbuffers(1, &depthBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer);

    glRenderbufferStorage(
        GL_RENDERBUFFER,
        GL_DEPTH_COMPONENT32F,
        _resolutionX,
        _resolutionZ
    );

    glFramebufferRenderbuffer(
        GL_FRAMEBUFFER,
        GL_DEPTH_ATTACHMENT,
        GL_RENDERBUFFER,
        depthBuffer
    );

    // We only need the depth attachment.
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        glDeleteRenderbuffers(1, &depthBuffer);
        glDeleteFramebuffers(1, &framebuffer);

        throw std::runtime_error("Height map framebuffer is incomplete.");
    }

    // 4. Save OpenGL state

    GLint previousProgram;
    GLint previousViewport[4];
    GLint previousDepthFunction;

    GLboolean previousDepthMask;
    GLboolean previousDepthTest = glIsEnabled(GL_DEPTH_TEST);
    GLboolean previousCullFace = glIsEnabled(GL_CULL_FACE);
    GLboolean previousBlend = glIsEnabled(GL_BLEND);

    glGetIntegerv(GL_CURRENT_PROGRAM, &previousProgram);
    glGetIntegerv(GL_VIEWPORT, previousViewport);
    glGetIntegerv(GL_DEPTH_FUNC, &previousDepthFunction);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &previousDepthMask);

    // 5. Prepare rendering

    glViewport(0, 0, _resolutionX, _resolutionZ);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);

    // Render both sides of surfaces.
    glDisable(GL_CULL_FACE);

    glDisable(GL_BLEND);

    glClearDepth(1.0);
    glClear(GL_DEPTH_BUFFER_BIT);

    // 6. Set up shaders


    ShaderTable::RenderTarget previousRenderTarget = shaderTable.currentRenderTarget;
    shaderTable.currentRenderTarget = ShaderTable::HEIGHTMAP;
    Shader& heightMapMainShader = shaderTable.GetShader();
    Shader& heightMapTessellationShader = shaderTable.GetTessellationShader();
	Shader& heightMapSurfaceC0TessellationShader = shaderTable.GetSurfaceC0TessellationShader();
    Shader& heightMapSurfaceC2TessellationShader = shaderTable.GetSurfaceC2TessellationShader();
    Shader& heightMapGregoryShader = shaderTable.GetGregoryShader();

    heightMapMainShader.use();
    heightMapMainShader.setMat4("view", view);
    heightMapMainShader.setMat4("projection", projection);
    heightMapMainShader.setInt("useHeight", 0);
    heightMapMainShader.setInt("clip", 0);

    heightMapTessellationShader.use();
    heightMapTessellationShader.setMat4("view", view);
    heightMapTessellationShader.setMat4("projection", projection);
    heightMapTessellationShader.setVec2(
        "viewportSize",
        aa::vec2(
            static_cast<float>(_resolutionX),
            static_cast<float>(_resolutionZ)
        )
    );
    heightMapTessellationShader.setInt("clip", 0);
    heightMapTessellationShader.setInt("clipTex", 0);

    heightMapSurfaceC0TessellationShader.use();
    heightMapSurfaceC0TessellationShader.setMat4("view", view);
    heightMapSurfaceC0TessellationShader.setMat4("projection", projection);
    heightMapSurfaceC0TessellationShader.setVec2(
        "viewportSize",
        aa::vec2(
            static_cast<float>(_resolutionX),
            static_cast<float>(_resolutionZ)
        )
    );
    heightMapSurfaceC0TessellationShader.setInt("clip", 0);
    heightMapSurfaceC0TessellationShader.setInt("clipTex", 0);

    heightMapSurfaceC2TessellationShader.use();
    heightMapSurfaceC2TessellationShader.setMat4("view", view);
    heightMapSurfaceC2TessellationShader.setMat4("projection", projection);
    heightMapSurfaceC2TessellationShader.setVec2(
        "viewportSize",
        aa::vec2(
            static_cast<float>(_resolutionX),
            static_cast<float>(_resolutionZ)
        )
    );
    heightMapSurfaceC2TessellationShader.setInt("clip", 0);
    heightMapSurfaceC2TessellationShader.setInt("clipTex", 0);

    heightMapGregoryShader.use();
    heightMapGregoryShader.setMat4("view", view);
    heightMapGregoryShader.setMat4("projection", projection);
    heightMapGregoryShader.setVec2(
        "viewportSize",
        aa::vec2(
            static_cast<float>(_resolutionX),
            static_cast<float>(_resolutionZ)
        )
    );
    heightMapGregoryShader.setInt("clip", 0);
    heightMapGregoryShader.setInt("clipTex", 0);

    // 7. Draw geometry

    for (int i = 1; i < shapes.size(); i++)
    {
        heightMapMainShader.use();
        heightMapMainShader.setInt("clip", 0);

        heightMapTessellationShader.use();
        heightMapTessellationShader.setInt("clip", 0);

        Shape* shape = ShapeTable::GetShapeByID(shapes[i]);
        if(dynamic_cast<ISurface*>(shape))
        {
            shape->Draw();
        }
    }

    shaderTable.currentRenderTarget = previousRenderTarget;

    // 8. Read depth buffer

    std::vector<float> depthValues(
        _resolutionX * _resolutionZ
    );

    GLint previousPackAlignment;
    glGetIntegerv(GL_PACK_ALIGNMENT, &previousPackAlignment);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);

    glReadPixels(
        0,
        0,
        _resolutionX,
        _resolutionZ,
        GL_DEPTH_COMPONENT,
        GL_FLOAT,
        depthValues.data()
    );

    // 9. Convert depth values into world-space heights

    std::vector<float> heightMap(
        _resolutionX * _resolutionZ,
        0.0f
    );

    for (unsigned int z = 0; z < _resolutionZ; z++)
    {
        unsigned int flippedZ = _resolutionZ - 1 - z;
        for (unsigned int x = 0; x < _resolutionX; x++)
        {
            unsigned int srcIndex = flippedZ * _resolutionX + x;
            unsigned int dstIndex = z * _resolutionX + x;

            float depthValue = depthValues[srcIndex];

            // No geometry was rendered at this pixel.
            if (depthValue >= 1.0f)
                //heightMap[dstIndex] = 0.0f;
                continue;

            // Orthographic depth conversion.
            float distanceFromCamera =
                nearPlane + depthValue * (farPlane - nearPlane);

            float worldY = cameraY - distanceFromCamera;

            heightMap[dstIndex] = std::max(worldY, heightMap[dstIndex]);
        }
    }

    // 10. Restore OpenGL state

    glBindFramebuffer(GL_FRAMEBUFFER, previousFramebuffer);

    glViewport(
        previousViewport[0],
        previousViewport[1],
        previousViewport[2],
        previousViewport[3]
    );

    glUseProgram(previousProgram);

    glDepthFunc(previousDepthFunction);
    glDepthMask(previousDepthMask);

    if (previousDepthTest)
        glEnable(GL_DEPTH_TEST);
    else
        glDisable(GL_DEPTH_TEST);

    if (previousCullFace)
        glEnable(GL_CULL_FACE);
    else
        glDisable(GL_CULL_FACE);

    if (previousBlend)
        glEnable(GL_BLEND);
    else
        glDisable(GL_BLEND);

    glPixelStorei(GL_PACK_ALIGNMENT, previousPackAlignment);

    glDeleteRenderbuffers(1, &depthBuffer);
    glDeleteFramebuffers(1, &framebuffer);

	return heightMap;
}
