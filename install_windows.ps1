# Installazione e compilazione automatica OpenSimWheel Hub (C++20) su Windows
winget install --id Git.Git -e --silent --accept-package-agreements --accept-source-agreements
winget install --id Kitware.CMake -e --silent --accept-package-agreements --accept-source-agreements
winget install --id Microsoft.VisualStudio.2022.BuildTools -e --silent --override "--quiet --wait --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"

$env:Path = [System.Environment]::GetEnvironmentVariable("Path","Machine") + ";" + [System.Environment]::GetEnvironmentVariable("Path","User")
git clone "https://github.com/AltursSimracer/OpenSimWheel-Linux-Bridge-.git" "$env:USERPROFILE\OpenSimWheel"
cd "$env:USERPROFILE\OpenSimWheel"
cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Release
cmake --build cpp/build --config Release
Copy-Item "config.ini","osw_bridge.ini" "cpp\build\Release\" -Force
Copy-Item "web" "cpp\build\Release\" -Recurse -Force
Start-Process ".\cpp\build\Release\opensimwheel_hub.exe"
