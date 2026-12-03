// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#ifndef HAND_STATE_MACHINE_HPP_
#define HAND_STATE_MACHINE_HPP_

#include <cstdint>
#include <string>
#include <vector>

/**
 * @brief Operational states of the qb SoftHand state machine.
 */
enum class HandState {
  NOT_INITIALIZED, /**< The hand has not been initialized. */
  INITIALIZING,    /**< Initialization of the hand is in progress. */
  IDLE,            /**< The hand is initialized and waiting for commands. */
  MOVING,          /**< The hand is executing a motion command. */
  EMERGENCY_STOP   /**< The hand is in emergency-stop state. */
};

/**
 * @brief Commands and events accepted or requested by the HLD client/server.
 */
enum class Event {
  EXIT,            /**< Exit the interactive client. */
  INIT_QBSOFTHAND, /**< Initialize the qb SoftHand. */
  SET_CLOSURE,     /**< Set closure position, velocity, and current. */
  SET_QUEUE,       /**< Enable or disable command queueing. */
  IS_INITIALIZED,  /**< Query initialization status. */
  IS_HOLDING,      /**< Query whether the hand is holding an object. */
  GET_POSITION,    /**< Query the current hand position. */
  GET_CURRENT,     /**< Query the current motor current. */
  GET_VELOCITY,    /**< Query the current motor velocity. */
  STOP,            /**< Execute an emergency stop. */
  UNKNOWN          /**< Unrecognized command or event. */
};

/**
 * @brief Tracks hand state and validates commands for the HLD client and
 * server.
 * The state machine defines which events are valid in each operational state
 * and provides command parsing and user-facing command descriptions.
 */
class HandStateMachine {
 public:
  /**
   * @brief Get the current hand state.
   * @return HandState Current operational state.
   */
  HandState get_state() const { return state; };

  /**
   * @brief Update the current hand state.
   * @param new_state New operational state to store.
   */
  void update_state(HandState new_state) { state = new_state; };

  /**
   * @brief Determine whether an event is valid in the current state.
   * @param event Event to validate.
   * @return true If the event is allowed in the current state; false otherwise.
   */
  bool validate_event(const Event& event) const {
    switch (state) {
      case HandState::NOT_INITIALIZED:
        return event == Event::INIT_QBSOFTHAND ||
               event == Event::IS_INITIALIZED || event == Event::EXIT;
      case HandState::INITIALIZING:
        return event == Event::IS_INITIALIZED || event == Event::EXIT ||
               event == Event::IS_HOLDING;
      case HandState::IDLE:
        return event == Event::SET_CLOSURE || event == Event::SET_QUEUE ||
               event == Event::GET_POSITION || event == Event::GET_CURRENT ||
               event == Event::GET_VELOCITY || event == Event::STOP ||
               event == Event::IS_INITIALIZED || event == Event::EXIT ||
               event == Event::IS_HOLDING;
      case HandState::MOVING:
        return event == Event::SET_CLOSURE || event == Event::SET_QUEUE ||
               event == Event::GET_POSITION || event == Event::GET_CURRENT ||
               event == Event::GET_VELOCITY || event == Event::STOP ||
               event == Event::IS_INITIALIZED || event == Event::EXIT ||
               event == Event::IS_HOLDING;
      case HandState::EMERGENCY_STOP:
        return event == Event::IS_INITIALIZED ||
               event == Event::INIT_QBSOFTHAND || event == Event::EXIT ||
               event == Event::IS_HOLDING;
      default:
        return false;
    }
  }

  /**
   * @brief Get the accepted parameter counts for a command event.
   * @param event Command event to inspect.
   * @return std::vector<int8_t> Accepted parameter counts; {-1} for unknown
   * events.
   */
  static std::vector<int8_t> get_expected_parameter_count(const Event& event) {
    switch (event) {
      case Event::EXIT:
        return {0};
      case Event::INIT_QBSOFTHAND:
        return {0, 2};  // accepts no parameters or device_name and baud_rate
      case Event::SET_CLOSURE:
        return {3};  // expects 3 parameter: closure percentage value, current
                     // value and velocity value
      case Event::SET_QUEUE:
        return {1};  // expects 1 parameter: queue value
      case Event::IS_INITIALIZED:
        return {0};  // no parameters expected
      case Event::IS_HOLDING:
        return {0};  // no parameters expected
      case Event::GET_POSITION:
        return {0};  // no parameters expected
      case Event::GET_CURRENT:
        return {0};  // no parameters expected
      case Event::GET_VELOCITY:
        return {0};  // no parameters expected
      case Event::STOP:
        return {0};
      default:
        return {-1};  // unknown command
    }
  }

  /**
   * @brief Convert an interactive command word to an event.
   * @param command_string Command word entered by the user.
   * @return Event Matching event, or Event::UNKNOWN for an unrecognized word.
   */
  static Event parse_command(const std::string& command_string) {
    if (command_string == "exit") {
      return Event::EXIT;
    } else if (command_string == "init") {
      return Event::INIT_QBSOFTHAND;
    } else if (command_string == "set") {
      return Event::SET_CLOSURE;
    } else if (command_string == "queue") {
      return Event::SET_QUEUE;
    } else if (command_string == "state") {
      return Event::IS_INITIALIZED;
    } else if (command_string == "holding") {
      return Event::IS_HOLDING;
    } else if (command_string == "position") {
      return Event::GET_POSITION;
    } else if (command_string == "current") {
      return Event::GET_CURRENT;
    } else if (command_string == "velocity") {
      return Event::GET_VELOCITY;
    } else if (command_string == "stop") {
      return Event::STOP;
    }
    return Event::UNKNOWN;
  };

  /**
   * @brief Get a human-readable description of the current hand state.
   * @return std::string State name suitable for console output.
   */
  std::string get_state_string() {
    switch (state) {
      case HandState::NOT_INITIALIZED:
        return "Not Initialized";
      case HandState::INITIALIZING:
        return "Initializing";
      case HandState::IDLE:
        return "Idle";
      case HandState::MOVING:
        return "Moving";
      case HandState::EMERGENCY_STOP:
        return "Emergency Stop";
      default:
        return "Unknown State";
    }
  };

  /**
   * @brief Convert an event to its interactive command name.
   * @param event Event to convert.
   * @return std::string User-facing command name.
   */
  static std::string event_to_string(const Event& event) {
    switch (event) {
      case Event::EXIT:
        return "Exit";
      case Event::INIT_QBSOFTHAND:
        return "Init";
      case Event::SET_CLOSURE:
        return "Set";
      case Event::SET_QUEUE:
        return "Queue";
      case Event::IS_INITIALIZED:
        return "State";
      case Event::IS_HOLDING:
        return "Holding";
      case Event::GET_POSITION:
        return "Position";
      case Event::GET_CURRENT:
        return "Current";
      case Event::GET_VELOCITY:
        return "Velocity";
      case Event::STOP:
        return "Stop";
      default:
        return "Unknown";
    }
  };

  /**
   * @brief Get a description of an event for interactive client output.
   * @param event Event to describe.
   * @return std::string Short description of the event or command.
   */
  static std::string get_event_info(const Event& event) {
    switch (event) {
      case Event::EXIT:
        return "Exiting the client.";
      case Event::INIT_QBSOFTHAND:
        return "Initializing the IQBSoftHand.";
      case Event::SET_CLOSURE:
        return "Setting the closure of the hand.";
      case Event::SET_QUEUE:
        return "Setting the queue for the hand.";
      case Event::IS_INITIALIZED:
        return "Checking if the hand is initialized.";
      case Event::IS_HOLDING:
        return "Checking if the hand is holding an object";
      case Event::GET_POSITION:
        return "Getting the position of the hand.";
      case Event::GET_CURRENT:
        return "Getting the current of the hand.";
      case Event::GET_VELOCITY:
        return "Getting the velocity of the hand.";
      case Event::STOP:
        return "Executing emergency stop on the hand.";
      default:
        return "Unknown command.";
    }
  };

  /**
   * @brief Build a formatted list of all available interactive commands.
   * @return std::string Command names and descriptions separated for console
   * output.
   */
  std::string get_all_events_info() const {
    const Event events[] = {Event::EXIT,           Event::INIT_QBSOFTHAND,
                            Event::SET_CLOSURE,    Event::SET_QUEUE,
                            Event::IS_INITIALIZED, Event::IS_HOLDING,
                            Event::GET_POSITION,   Event::GET_CURRENT,
                            Event::GET_VELOCITY,   Event::STOP};

    std::string result = "\nAvailable commands:";
    for (const Event event : events)
        {
            if (!result.empty())
            {
                result += "\n-----\n";
            }
            result += "Command: " + event_to_string(event) +
                "\n Info: " + get_event_info(event);
    }
    return result;
  };

 private:
  /** @brief Current operational state of the qb SoftHand. */
  HandState state = HandState::NOT_INITIALIZED;
};

#endif  // HAND_STATE_MACHINE_HPP
