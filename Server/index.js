// ========================
// 1. Node.js Server Code
// ========================

const express = require("express");
const cors = require("cors");
const app = express();
const port = 3000;

app.use(cors());
app.use(express.json()); 

let deliveryStatus = "IDLE"; // idle, in-transit, returning
let lastCommand = "";
let destination = "";
let lastCommandTime = null;

app.get("/updateStatus", (req, res) => {
  const status = req.query.status;
  if (status) {
    deliveryStatus = status;
    console.log("[STATUS UPDATE] =>", deliveryStatus);
    res.send("Status updated");
  } else {
    res.status(400).send("No status provided");
  }
});

app.get("/getStatus", (req, res) => {
  res.json({
    status: deliveryStatus,
    destination,
    lastCommandTime
  });
});

app.post("/send-command", (req, res) => {
  if (deliveryStatus !== "IDLE") {
    return res.status(403).json({ message: "Robot is busy", status: deliveryStatus });
  }

  const command = req.body.command;
  if (!command) return res.status(400).json({ message: "No command provided" });

  lastCommand = command;
  deliveryStatus = "In-Transit";
  destination = getRoomNameFromCommand(command);
  lastCommandTime = new Date().toLocaleString();

  console.log("[COMMAND SENT] =>", command);

  res.json({
    message: "Command accepted",
    status: deliveryStatus,
    destination,
    lastCommandTime
  });
});

app.get("/getCommand", (req, res) => {
  console.log("Getting Command => "+ lastCommand)
  res.send(lastCommand);
  lastCommand = "";
});

function getRoomNameFromCommand(command) {
  const roomMap = {
    "FLCURD": "Room 1",
    "FRCULD": "Room 2",
    "FFLCURFD": "Room 3",
    "FFFCUFFD": "Room 4",
    "FRFRFR": "Room 5",
    "LLFFLL": "Room 6",
    "FRFFRL": "Room 7",
    "FFLRFL": "Room 8"
  };
  return roomMap[command] || "Unknown";
}

app.listen(port, () => {
  console.log(`🚀 Server running on http://localhost:${port}`);
});
