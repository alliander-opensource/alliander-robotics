<!--
SPDX-FileCopyrightText: Alliander N. V.
SPDX-License-Identifier: Apache-2.0
-->

# Behavior trees

Several behavior tree configurations can be found in `alliander_behavior`'s `behavior_trees` folder.

> **Note:** these behaviors are different from Nav2's built-in behavior tree. The behaviors described here run on platform level, and will often call actions that, in turn, trigger Nav2's `NavigateToPose` behavior tree (including its recovery behaviors).

## Trees

Below is a list of the trees that are currently available. These trees incorporate re-usable behaviors, which are detailed in a later section.

### Patrol and charge

`patrol_and_charge.xml` is a behavior tree for an autonomously navigating robot, e.g. a Husarion Panther or Lynx.

```text
BehaviorTree PatrolAndCharge
└── Sequence
    ├── Script InitRoute (route_size := 0; waypoint_index := 0; navigation_failures := 0)
    └── Repeat (num_cycles = -1, runs forever)
        └── ReactiveFallback
            ├── SubTree Charge
            ├── SubTree EvaluateDiagnostics (pauses navigation on diagnostics fault)
            ├── Sequence StopCurrentRoute (if a Stop command comes in)
            │   ├── TriggerReceived StopRequested (service listening on stop_navigation)
            │   ├── Script (route_size := 0)
            │   └── PublishStatus ("Navigation stopped")
            ├── Sequence ApplyNewRoute (if a new route is received)
            │   ├── ReceiveRoute (subscription to waypoints)
            │   ├── Script (waypoint_index := 0; navigation_failures := 0)
            │   └── PublishStatus ("New route received")
            ├── SubTree GoToGoalPose (follows a single goal pose, e.g. from RViz)
            ├── Sequence PatrolIfRoute
            │   ├── ScriptCondition (route_size > 1)
            │   └── SubTree Patrol
            └── Sequence Idle
                ├── PublishStatus ("Idle: waiting for route")
                └── Sleep (msec = 5000)
```

The tree first initializes the route-related blackboard entries, then repeats the `ReactiveFallback` forever. The children of the `ReactiveFallback` are ticked in order of priority, and are re-evaluated on every tick, so a higher-priority branch can interrupt (halt) a lower-priority branch that is still running.

First, if charging is necessary (battery level is low), `Charge` executes. If battery level is fine, `EvaluateDiagnostics` checks whether all monitored diagnostics are healthy; if not, navigation is paused (see below). If not, it checks whether a `Stop` command was given and `StopCurrentRoute` needs to execute. Next, it checks whether a new route is available and `ApplyNewRoute` should run. Note that a new route will not interrupt `Charge` with this design. If a single goal pose was sent (e.g. from RViz), `GoToGoalPose` navigates to it. Otherwise, the vehicle will `Patrol`, but only if it has a route. If all else fails, the robot will `Idle`, publishing a status that it is waiting for a route.

## Subtrees

### EvaluateDiagnostics

```text
BehaviorTree EvaluateDiagnostics
└── ReactiveSequence
    ├── HasDiagnosticsFault (SUCCESS if any monitored diagnostic is ERROR or STALE)
    └── Sequence
        ├── PublishStatus ("Navigation paused: diagnostics fault")
        └── KeepRunningUntilFailure
            └── AlwaysSuccess (keeps the subtree RUNNING while the fault persists)
```

`HasDiagnosticsFault` subscribes to the diagnostics topic and tracks the latest status of every diagnostic listed in the ROS parameter `diagnostics.monitored_names`. Each monitored diagnostic starts as `STALE`, and is marked `STALE` again if no update was received within `stale_timeout_ms` (set via the global blackboard entry `@stale_timeout_ms`). The node returns `SUCCESS` (fault) if any monitored diagnostic is `ERROR` or `STALE`, and `FAILURE` (healthy) otherwise; `WARN` levels are only logged.

Because `EvaluateDiagnostics` is the first child of the `ReactiveFallback`, a fault halts whichever lower-priority branch is running. Halting `NavigateToPose` cancels the goal in Nav2, which stops the robot. The subtree then stays `RUNNING` until the `ReactiveSequence` re-evaluates `HasDiagnosticsFault` and it returns `FAILURE`, at which point the fallback continues to the next branches. Since `Patrol` was halted before `IncrementWaypoint`, it resumes navigation towards the same waypoint. Note that a diagnostics fault also interrupts `Charge`, including docking.

### Charge

```text
BehaviorTree Charge
└── Sequence
    ├── IsBatteryBelow (subscribes to battery messages, SUCCESS if below threshold or stale)
    ├── Fallback DockWithAlert
    │   ├── RetryUntilSuccessful (num_attempts := 5)
    │   │   └── CallTriggerAction DockRobot (calls dock_robot action server)
    │   └── Sequence
    │       ├── PublishStatus ("ALERT: Failed to dock after 5 attempts")
    │       ├── Sleep (dock_retry_delay_ms)
    │       └── AlwaysFailure
    ├── SubTree WaitUntilCharged
    │   └── Timeout (charge_timeout_ms)
    │       └── Inverter (turns it into "is battery above")
    │           └── KeepRunningUntilFailure
    │               └── IsBatteryBelow
    └── UndockRobot (calls undock_robot action server)
```

This subtree starts when `IsBatteryBelow` returns `SUCCESS`. It then tries to dock the robot a few times, publishing an alert if it fails. If docking is successful, the robot waits until it is charged (or until the timeout expires). Then it undocks and the subtree completes.

### GoToGoalPose

```text
BehaviorTree GoToGoalPose
└── Sequence
    ├── ReceiveWaypoint (subscription to goal_pose, SUCCESS when a new pose is received)
    ├── PublishStatus ("Goal pose received")
    └── NavigateToPose (calls Nav2's BT for navigation with recovery)
```

This subtree lets an operator send a single goal pose, e.g. via RViz's *2D Goal Pose* tool, which publishes on `goal_pose`. When a new pose is received, it is stored in the blackboard as `current_waypoint`, a status is published, and Nav2's `NavigateToPose` action is called to drive to it. Because `GoToGoalPose` has a higher priority than `PatrolIfRoute` in the `ReactiveFallback`, a goal pose interrupts an active patrol. Once the goal is reached (or navigation fails), the patrol continues with the current route, if there is one.

Note that, unlike `Patrol`, a goal pose is not resumed after an interruption: if `EvaluateDiagnostics`, `Charge`, a stop request, or a new route halts navigation, the goal pose is discarded and has to be sent again. A new goal pose sent while navigating to the previous one does not preempt it, because `ReceiveWaypoint` is not ticked again while `NavigateToPose` is still running.

### Patrol

```text
BehaviorTree Patrol
└── Sequence
    ├── SubTree GetCurrentWaypoint
    │   ├── SelectWaypoint (selects waypoint_index from route in blackboard)
    │   ├── FromLL (turns GPS waypoint into local map frame point)
    │   └── MakePose (turns map_point into PoseStamped)
    ├── Fallback
    │   ├── Sequence (navigates to current waypoint)
    │   │   ├── NavigateToPose (calls Nav2's BT for navigation with recovery)
    │   │   └── Script (navigation_failures := 0)
    │   └── Sequence NavigationFailed (skips to next waypoint)
    │       ├── Script (navigation_failures += 1)
    │       ├── PublishStatus ("Navigation to waypoint failed, skipping it")
    │       └── Sleep (navigation_retry_delay_ms)
    ├── Fallback (if all waypoints failed, abandon route)
    │   ├── ScriptCondition (navigation_failures < route_size)
    │   └── Sequence AbandonRoute
    │       ├── PublishStatus ("ALERT: navigation failed for every waypoint, abandoning route")
    │       └── Script (route_size := 0)
    └── Script IncrementWaypoint (waypoint_index wraps to 0 after the last waypoint)
```

This subtree selects the current waypoint from the blackboard's `route` entry, then turns the GPS coordinates into a pose in the map frame. It then calls Nav2's `NavigateToPose` action, which handles re-planning, costmap clearing, and other recovery behaviors. If navigation fails, the failure is counted and the robot skips to the next waypoint. If navigation has failed for every waypoint in a row, the route is abandoned by setting `route_size` to 0. Finally, `waypoint_index` is incremented, wrapping back to the first waypoint after the last one (BT.CPP scripts have no modulo operator, so this uses a ternary expression).
