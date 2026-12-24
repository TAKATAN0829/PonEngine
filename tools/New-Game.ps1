param(
    [Parameter(Mandatory)]
    [ValidatePattern('^[A-Za-z][A-Za-z0-9_-]*$')]
    [string]$Name
)
$ErrorActionPreference = 'Stop'

# 生成先の確認
$engine = (Resolve-Path "$PSScriptRoot/..").Path
$game = Join-Path (Split-Path $engine -Parent) $Name
if (Test-Path -LiteralPath $game) { throw "Already exists: $game" }

# エンジンのURLとリビジョンを取得
$url = git -C $engine remote get-url origin
if ($LASTEXITCODE -ne 0) { throw 'Missing PonEngine origin' }
$revision = git -C $engine rev-parse HEAD
if ($LASTEXITCODE -ne 0) { throw 'Missing PonEngine commit' }

function Invoke-GameGit {
    & git -C $game @args
    if ($LASTEXITCODE -ne 0) { throw "Git failed: $args" }
}

# ゲーム用リポジトリの作成
New-Item -ItemType Directory -Path $game | Out-Null
Invoke-GameGit init -b main
# Use the local checkout for unpublished commits. Keep the portable URL in .gitmodules.
Invoke-GameGit -c protocol.file.allow=always submodule add -- $engine externals/PonEngine
Invoke-GameGit -C externals/PonEngine checkout --detach $revision
Invoke-GameGit config -f .gitmodules submodule.externals/PonEngine.url $url
Invoke-GameGit add .gitmodules externals/PonEngine

# プロジェクト設定とソースのコピー
$source = "$game/externals/PonEngine/project"
$dest = "$game/project/$Name"
New-Item -ItemType Directory -Path $dest | Out-Null
Copy-Item "$source/.editorconfig" "$game/project/"
Copy-Item "$source/../.gitignore" $game
Add-Content "$game/.gitignore" "`n/project/$Name/resources/shaders/"
foreach ($item in 'application','main.cpp','scene.txt') {
    Copy-Item "$source/Application/$item" $dest -Recurse
}

# シェーダー以外の素材をコピー
New-Item -ItemType Directory -Path "$dest/resources" | Out-Null
foreach ($asset in Get-ChildItem -LiteralPath "$source/Application/resources") {
    if ($asset.Name -eq 'shaders') { continue }
    Copy-Item -LiteralPath $asset.FullName -Destination "$dest/resources" -Recurse
}

# ソリューションの生成
$solution = Get-Content "$source/PonEngine.slnx" -Raw -Encoding UTF8
$solution = $solution.Replace('Path="externals/', 'Path="../externals/PonEngine/project/externals/')
$solution = $solution.Replace('Path="PonEngine/', 'Path="../externals/PonEngine/project/PonEngine/')
$solution = $solution.Replace('Application/Application.vcxproj', "$Name/$Name.vcxproj")
Set-Content "$game/project/$Name.slnx" $solution.TrimEnd() -Encoding UTF8

# プロジェクト参照とシェーダーコピー設定
$project = Get-Content "$source/Application/Application.vcxproj" -Raw -Encoding UTF8
$project = $project.Replace('<RootNamespace>Application</RootNamespace>', "<RootNamespace>$Name</RootNamespace>")
$project = $project.Replace('$(ProjectDir)..\</PonRoot>', '$(ProjectDir)..\..\externals\PonEngine\project\</PonRoot>')
$project = $project.Substring(0, $project.LastIndexOf('</Project>')) + @'
  <Target Name="CopyEngineShaders" BeforeTargets="PrepareForBuild">
    <ItemGroup>
      <EngineShader Include="$(PonRoot)Application\resources\shaders\*.hlsl*" />
    </ItemGroup>
    <Copy SourceFiles="@(EngineShader)" DestinationFolder="$(ProjectDir)resources\shaders" SkipUnchangedFiles="true" />
  </Target>
</Project>
'@
$null = [xml]$project
Set-Content "$dest/$Name.vcxproj" $project.TrimEnd() -Encoding UTF8
Copy-Item "$source/Application/Application.vcxproj.filters" "$dest/$Name.vcxproj.filters"
Invoke-GameGit add .gitignore project
Write-Host "$game/project/$Name.slnx"
