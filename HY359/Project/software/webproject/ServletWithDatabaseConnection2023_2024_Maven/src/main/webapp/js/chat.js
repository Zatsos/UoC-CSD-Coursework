function getAllMessages() {
    return new Promise((resolve, reject) => {
        var xhr = new XMLHttpRequest();
        var bookingId = document.getElementById('bookingId').value;

        if(bookingId.trim()===''){
            return;
        }

        xhr.open("GET", '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/Chat?bookingId=' + encodeURIComponent(bookingId), true);
        xhr.onload = function () {
            if (xhr.status === 200) {
                console.log("parsing messages");
                var messages = JSON.parse(xhr.responseText);
                var chatMessagesDiv = document.getElementById('chatMessages');
                chatMessagesDiv.innerHTML = '';

                messages.forEach(function (message) {
                    var messageDiv = document.createElement('div');
                    var messageContent = document.createElement('p');
                    var senderSpan = document.createElement('span');
                    var dateSpan = document.createElement('span');
                    var messageText = document.createTextNode(message.message);

                    senderSpan.textContent = message.sender + ': ';
                    dateSpan.textContent = new Date(message.datetime).toLocaleString();
                    dateSpan.style.fontSize = '0.8em';

                    messageContent.appendChild(senderSpan);
                    messageContent.appendChild(messageText);
                    messageDiv.appendChild(messageContent);
                    messageDiv.appendChild(dateSpan);
                    chatMessagesDiv.appendChild(messageDiv);
                    resolve();
                });
            } else {
                console.error('An error occurred fetching the chat messages:', xhr.responseText);
                reject();
            }
        };
        xhr.onerror = function () {
            console.error('An error occurred during the transaction');
        };
        xhr.send();
    });
}

setInterval(getAllMessages, 5000);

function sendChatMessage() {
    var bookingId = document.getElementById('bookingId').value;
    var sender = document.getElementById('sender').value;
    var messageText = document.getElementById('chatMessage').value;

    if (!messageText.trim()) {
        alert("Please enter a message.");
        return;
    }

    var xhr = new XMLHttpRequest();
    xhr.open("POST", '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/Chat', true);
    xhr.setRequestHeader("Content-Type", "application/json");

    var jsonData = JSON.stringify({
        "booking_id": bookingId,
        "sender": sender,
        "message": messageText,
        "datetime": FormatFix(new Date())
    });

    xhr.onload = function () {
        if (xhr.readyState===4 && xhr.status === 200) {
            document.getElementById('chatMessage').value = '';
            getAllMessages();
        } else {
            console.error('An error occurred sending the chat message:', xhr.responseText);
        }
    };

    xhr.send(jsonData);
}

function FormatFix(date) {
    return date.toISOString().slice(0, 19).replace('T', ' ');
}