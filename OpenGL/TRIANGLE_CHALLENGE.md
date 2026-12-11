Triangle challenge
==================

From the project root in PowerShell:

```powershell
git submodule update --init --recursive
cmake -S . -B buildDev
cmake --build buildDev --config Release --target glfwExample
Copy-Item .\triangleChallenge\trilist.dat .\buildDev\OpenGL\Release\trilist.dat -Force
Push-Location .\buildDev\OpenGL\Release
.\glfwExample.exe
Pop-Location
```

Press 9 to view the challenge. Space rotates, Z/X scales, and W/A/S/D moves the camera. The loader centers the original mesh and scales its longest axis to six units, calculates face normals, and uses the existing Blinn-Phong shader. The source data is maintained as a pinned Git submodule from the professor's repository.
