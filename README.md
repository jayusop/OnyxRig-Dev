# Onyx Rig — 기타 멀티 이펙트 프로세서 (VST3 / AU / Standalone)

GT-1000 계열 하드웨어 멀티 이펙터의 **기능·조작 체계**(블록 체인, 6노브 에디트, 패치 뱅크, 풋스위치/CTL, 익스프레션 페달, 튜너)를
블랙 톤 패널로 옮긴 macOS 기타 플러그인입니다. 앰프/캐비닛/이펙트 모델은 모두 독자 DSP 설계이며, BOSS/Roland의 로고·명칭·자산은 사용하지 않습니다.

![UI](Resources/Icon_512.png)

## 빌드

요구 사항: Xcode(Command Line Tools 포함), CMake 3.22+ (`brew install cmake`). JUCE 8.0.9는 `ThirdParty/JUCE`에 포함되어 있습니다
(없으면 `setup.sh`/`xcode.sh`가 자동으로 받아옵니다).

### Xcode에서 빌드

```sh
./xcode.sh            # build-xcode/OnyxRig.xcodeproj 생성 후 Xcode로 열기
```

Xcode 상단 스킴에서 CPU를 고릅니다:

| 스킴 | 구성 | 결과 |
|---|---|---|
| `OnyxRig_All - Apple Silicon` | Debug/Release_AppleSilicon | arm64 |
| `OnyxRig_All - Intel` | Debug/Release_Intel | x86_64 |
| `OnyxRig_All - Universal` | Debug/Release_Universal | arm64 + x86_64 |

`OnyxRig_VST3 / _AU / _Standalone - <CPU>` 스킴도 있습니다. Run(⌘R)은 Debug, Profile/Archive는 Release 구성을 사용하며,
플러그인 스킴은 Logic Pro / REAPER / GarageBand 중 설치된 호스트를 실행합니다.
산출물: `build-xcode/OnyxRig_artefacts/<구성>/{VST3,AU,Standalone}`

### 커맨드라인 빌드

```sh
./build.sh arm64      # Apple Silicon  -> build-arm64/
./build.sh x86_64     # Intel          -> build-x86_64/
./build.sh universal  # 유니버설        -> build-universal/
```

빌드 후 번들은 ad-hoc 서명되고, **현재 Mac에서 실행 가능한 경우** `~/Library/Audio/Plug-Ins/{VST3,Components}`에 설치됩니다
(끄려면 `cmake -DONYX_INSTALL_PLUGINS=OFF`). 아이콘을 수정했다면 `sh Tools/make_icons.sh` 후 다시 빌드하세요.

## 패널 사용법

| 조작부 | 기능 |
|---|---|
| LCD 체인 | 블록 클릭 = 선택, 더블클릭 = ON/OFF, 좌우 드래그 = 순서 변경 (AMP 타일은 왼쪽 AMP1 / 오른쪽 AMP2) |
| 1–6 노브 | 선택 블록의 현재 페이지 파라미터 (LCD 값 위를 드래그해도 됨, 더블클릭 = 기본값, Shift = 미세 조정) |
| SELECT 다이얼, ◀ ▶ | 체인 커서 이동 |
| ON/OFF · TYPE ◀▶ · PAGE ◀▶ | 블록 켜기/끄기, 모델 변경, 파라미터 페이지 |
| AMP 1/2 | 듀얼 앰프 편집 전환 (둘 다 켜면 병렬 + 팬/밸런스) |
| MOVE ◀▶ | 선택 블록 위치 이동 |
| PATCH | 패치 레벨, BPM, CTL1–3 할당, AMP A/B 밸런스 |
| MENU | 이름 변경, 초기화, 패치 목록, 가져오기/내보내기(.onyxpatch), 사용자 IR 로드, 시스템 설정 |
| WRITE | 사용자 슬롯(U01-1 … U50-4)에 저장 — 편집 중이면 LED 깜빡임 |
| BANK ▼▲ → 1–4 | 하드웨어처럼 뱅크 예약(깜빡임) 후 번호로 확정 |
| CTL 1–3 | 할당된 블록 토글 / TAP TEMPO / TUNER / AMP A/B |
| 익스프레션 페달 | 드래그 = 페달, 토 영역 클릭 = 와우 ON/OFF. 와우가 켜져 있으면 와우, 아니면 볼륨을 제어 (MIDI CC#11도 동일) |
| TUNER / TAP / TEMPO SYNC | 튜너(뮤트 선택), 탭 템포, 호스트 템포 동기화 |

MIDI 프로그램 체인지는 현재 뱅크 모드(USER/PRESET)의 패치를 선택합니다. 사용자 패치는
`~/Library/Application Support/Onyx Audio/Onyx Rig/UserPatches.xml`에 저장되어 모든 인스턴스가 공유합니다.

## 신호 처리

체인(순서 자유 변경): `WAH · COMP · OD1 · OD2 · AMP(1‖2) · NS · EQ1 · EQ2 · FX1–3 · DLY1–2 · REV · FV`

- **앰프 11종** (Crystal Clean, Tweed Bass, Black Panel, Brit Combo, Plexi 59, Brit 800, Boutique OD, Mark Lead, Hi-Gain 51,
  Recto Modern, Ultra Metal): 3극관 스테이지 캐스케이드(그리드 전류 비대칭 포화, 커플링 캡 바이어스 시프트에 의한 블로킹 디스토션,
  캐소드 바이패스, 밀러 LPF) → **해석적 TMB 톤스택**(Fender/Marshall/Vox/Modern/Mark 부품값, 3차 RC 전달함수를 쌍선형 변환, double 정밀도)
  → 푸시풀 파워앰프(크로스오버, 전원 새그, 프레즌스/레조넌스) → 출력 트랜스. 비선형부는 **내부 약 384 kHz**(44.1/48k에서 8배)로 오버샘플링.
- **캐비닛 8종 + 사용자 IR**: 스피커/인클로저/마이크 모델(공진, 콘 브레이크업, 근접효과, 마이크 위치·거리, 룸)로 크기 응답을 만들고
  켑스트럼으로 **최소위상 IR**을 합성해 제로 레이턴시 분할 컨볼루션으로 처리. WAV/AIFF IR 로드 가능.
- **OD/DS 12종**: 프리엠퍼시스, 오버샘플링된 클리핑(다이오드 피드백, 다이오드-그라운드, 비대칭, 트랜지스터 퍼즈 바이어스 드리프트,
  op-amp GBW 제한), 톤 네트워크, DIRECT MIX.
- **FX 14종**: Chorus, Dimension, Flanger, Phaser(4/8/12/Bi), Tremolo, Vibrato, Rotary, Uni-V, Touch Wah, Octave(플립플롭 분주),
  Pitch Shift, Slow Gear, Ring Mod, Slicer.
- **딜레이 6종**(Digital/Analog BBD/Tape wow·flutter/Ping-Pong/Modulate/Reverse), **리버브 5종**(Room/Hall/Plate: 8라인 모듈레이션 FDN,
  Spring: 분산 올패스 루프, Modulate). 끌 때 **꼬리가 자연스럽게 남는 스필오버**.
- 블록 ON/OFF와 모델 변경은 클릭 없는 크로스페이드, NS는 원음 입력을 키로 사용, 컴프 4종, 파라메트릭 EQ, YIN 튜너.

## 검증 도구

`OnyxTool`(빌드 시 함께 생성):

```sh
T=build-arm64/OnyxTool_artefacts/Release/OnyxTool
$T check          # 톤스택·캐비닛 응답, 앨리어싱, 드라이브 레벨, 튜너 정확도
$T render out/    # 합성 기타 DI로 팩토리 패치 20개 렌더 (WAV + 레벨/NaN 검사)
$T amps           # 앰프 모델별 레벨/밝기
$T uitest         # 패널 조작 시뮬레이션 + 상태 저장/복원
$T bench          # CPU 사용량
$T snapshot ui.png
```

현재 결과(Apple M 시리즈, 48 kHz): 하이게인 앰프 앨리어싱 −55 dB 이하, 클린/크런치 −64 dB 이하, 모든 앰프 GAIN 50에서 −18 dBFS RMS로
정렬, 듀얼 앰프 패치 1코어의 약 9%, `auval` 통과.

## 알려진 제한

- BOSS Tone Studio의 GT-1000 패치(.tsl) 파일은 읽지 않습니다 — "호환"은 블록 구성/조작 방식 기준입니다.
- 루퍼, 하모니스트, 외부 SEND/RETURN은 없습니다.
- AU는 일반 이펙트(`aufx`)로 등록되므로 Logic에서는 MIDI(PC/CC)가 전달되지 않습니다(VST3/Standalone은 동작).
- 내장 캐비닛은 합성 IR입니다. 실제 마이킹 IR을 원하면 MENU → Load User IR을 사용하세요.

## 라이선스

AGPL-3.0-or-later (JUCE를 AGPLv3로 사용). 서드파티 고지: `THIRD_PARTY_NOTICES.txt` (각 번들 `Contents/Resources`에도 포함).
BOSS, GT-1000은 Roland Corporation의 상표이며, 본 프로젝트는 Roland/BOSS와 무관합니다.
