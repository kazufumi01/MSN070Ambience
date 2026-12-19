; MSN070 Ambience — Windows インストーラー（Inno Setup 6）
; GitHub Actions から:  iscc /DMyAppVersion=<ver> packaging\win\MSN070-Ambience.iss
; AppId は製品ごとに固定。更新で変えない
#define MyAppName "MSN070 Ambience"
#define BaseName "MSN070-Ambience"
#define Target "MSN070Ambience"
#define AppGuid "{{B9360A12-6F13-4E7F-AE39-AB03B95C2FC1}"
#define SupportURL "https://github.com/kazufumi01/MSN070Ambience/issues"
#include "common.iss"
