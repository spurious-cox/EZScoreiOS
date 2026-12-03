import Foundation

extension Notification.Name {
    static let ezFocus = Notification.Name("EZFocusCommand")   // put the cursor back in the command field
    static let ezFollow = Notification.Name("EZFollowOutput")  // a command was sent: show the end of the output
    static let ezSleep = Notification.Name("EZSleep")          // show the splash (screen saver) now
}
