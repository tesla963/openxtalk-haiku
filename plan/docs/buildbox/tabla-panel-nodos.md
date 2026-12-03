| Categoria | Nodo (etiqueta de la interfaz) | Que hace (texto de la propia app) |
|---|---|---|
| Content | **3D Model** | Defines a 3D mesh that provides a shape to a character or object. |
| Content | **Animation** | Creates a 2D plane that plays a PNG sequence or displays an image. |
| Content | **8 Side Animation** | Allows you to set an animation for your character and object in different angles. |
| Content | **Sound** | Plays an MP3 file. |
| Content | **Label** | Allows you to display text inside an asset. |
| Content | **Trail** | Creates a trail that traces the asset’s movement path in a scene. |
| Controls | **Touch** | Enables connected nodes when the screen is activated by the touch or release of a finger, or the click or release of the mouse. |
| Controls | **Touch Move** | Allows the player to change the position of the asset by dragging it across the screen with either a finger or mouse. |
| Controls | **Touch Rotate** | Allows the player to change the rotation of the asset by dragging it across the screen with either a finger or mouse. |
| Controls | **Keyboard Button** | Assigns a button on the keyboard to activate any connected nodes. |
| Controls | **Keyboard Move** | Allows the player to move a kinematic asset by pressing the W, A, S, D keys. |
| Controls | **Touch Path** | Allows the asset to be moved from side to side by dragging left or right across the screen using a finger or mouse. |
| Controls | **Joystick** | This node sends a Vec2 signal when the screen region specified by the LeftBottom and RightTop attributes is touched. |
| Controls | **4 Way Swipe** | Allows the player to drag the screen in 4 directions, up, down, left, and right. |
| Controls | **Mouse Move** | This node sends a vec2 signal with new mouse position. |
| Controls | **Mouse Scroll** | This node sends a vec2 signal with scroll (mouse wheel) displacement. |
| Controls | **UI Button** | Allows the player to click or tap a specified area on the screen to activate any connected nodes. |
| Controls | **Mouse Button** | Assigns a Mouse Button that will activate any connected nodes. |
| Controls | **Is Touched** | Activates immediately as the player clicks the screen with a mouse or touches it with a finger. |
| Movement | **Jump** | Launches a Dynamic asset into a direction specified in the axis values |
| Movement | **Move** | Allows the asset to travel in the direction specified in the axis values. |
| Movement | **Float** | Allows the player to keep an asset afloat before and prevent it from falling to ground level. |
| Movement | **Rotate** | Allows the asset to rotate along the specified axis. |
| Movement | **Bounce** | Makes an asset bounce from a starting point to the specified height. |
| Movement | **Path Move** | Allows the asset to move forward on a continuous path in the direction of the End Point. |
| Movement | **Path Jump** | This node will allow you to jump on a path. |
| Movement | **Wave** | Applies a continuous wave motion to the asset. |
| Movement | **Motor** | Propels a hinge linker object forward. |
| Movement | **Set Scene Speed** | Sets the default path speed in the scene. To make the asset follow the scene path, use the Touch Move node or Path Move node. The Path Move node's spe... |
| Actions | **If Collide** | Creates a Collision Shape that triggers a reaction when a physics-based object makes contact. |
| Actions | **Switch** | Alternates between two different outputs when activated. When output A is activated, output B will be the next output to be activated. |
| Actions | **Event Observer** | Creates an Event within a World that can take a user to a different World or UI screen. |
| Actions | **Spawn** | Creates a specified asset in the scene at the current asset's location. |
| Actions | **Defeat** | Removes the asset from the world while activating any attached nodes. |
| Actions | **Set Color** | Applies a color overlay to any 3D model or image in the asset. |
| Actions | **Scale Animation** | Changes the asset size over time. Amount specified in the axis fields. |
| Actions | **Position Animation** | Changes the asset's position over time to the length and direction specified in the axis fields. |
| Actions | **Wake Up** | Activates any connected nodes when a character comes within the specified distance. |
| Actions | **Add Point** | Increases the point score type by a specified amount. |
| Actions | **Rotation Animation** | Rotates an asset over time. Amount specified in the axis' fields. |
| Actions | **Timer** | Enables a number of seconds to be counted down before the Timeout output can activate another node. |
| Actions | **Level Selector** | Advances to the next scene after the World restarts if the Next input as been activated. |
| Actions | **Play Animation** | Plays the scene animation of the asset. |
| Actions | **Health** | Gives the asset hit points, or a health amount that determines when an asset is defeated, damaged, and healed. |
| Actions | **Damage** | Applies damage to this asset or one it collides with by subtracting from a Health amount specified by a Health Node. |
| Actions | **Set Random Color** | Applies a random color as an overlay to an asset that has a 3D Model node or an Animation Node. |
| Actions | **Set Background Color** | Changes the color of the world background. |
| Actions | **Position Limiter** | Keeps the asset position contained within a boundary specified by the minimum and maximum axis values. |
| Actions | **Random** | Activates one of its outputs at random based on a 0-1 decimal value. |
| Actions | **Random 5** | Activates one of five connected nodes at random. |
| Actions | **Set Physics** | Changes the physics settings on an asset. This will override the physics settings on the start node. |
| Actions | **Send** | Creates a special kind of event that activates a Receive node containing the same event name. |
| Actions | **Receive** | Receives a special kind of event from a Send node and activates all connected nodes. Event to receive specified in the specified by the Event Name att... |
| Actions | **Camera Shake** | Applies a continuous shake to the camera. |
| Actions | **Camera Position** | Moves the camera in the direction specified by the axis values over time. |
| Actions | **Camera Rotation** | Rotates the camera in the direction specified by the axis values over time. |
| Actions | **Camera FOV** | Changes the camera's field of view over time. |
| Actions | **Camera Position Animation** | Moves the camera in a direction specified by the axis values over time. |
| Actions | **Camera Rotation Animation** | Rotates the camera in a direction specified by the axis values.  |
| Advanced | **State Machine** | This node keeps only one input active at a time. Each input and output row represents a single state. When the input of one state is active, the other... |
| Advanced | **Remove** | Removes the asset from the World during gameplay. |
| Advanced | **Script** | Allows you to create a custom node in JavaScript. |
| Advanced | **Delay** | Delays the activation of the next node by the number of seconds specified. |
| Advanced | **Global Counter** | Creates a counter that increases when this node activates. |
| Advanced | **Texture Scroller** | Applies continuous movement to the textures on the surface of all 3D Models attached to the asset. |
| Advanced | **Printer** | Creates a log entry that could be found in the Script Logs Panel inside the Preview Window. |
| Advanced | **Shop Item Placeholder** | Allows the asset to be replaced by one purchased by the player using a Coin Shop Button. |
| Monetization | **Rewarded Video** | Allows an integrated ad network from the SDKs tab in the Project Settings to play a full screen rewarded video ad. |
| Monetization | **Interstitial** | Allows an integrated ad network from the SDKs tab in the Project Settings to play a full-screen interstitial ad. |
| Monetization | **Purchase** | Processes a purchase using a bundle ID. Once the purchase is successful, any nodes connected to the “End” output will be activated. |
