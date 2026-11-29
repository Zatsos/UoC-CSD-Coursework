document.addEventListener('DOMContentLoaded', function() {
    document.getElementById('adminLoginForm').addEventListener('submit', function(event) {
        event.preventDefault();
        var username = document.getElementById('username').value;
        var password = document.getElementById('password').value;

        if(username === 'admin' && password === 'admin12*') {
            document.getElementById('errorMessage').style.display='none';
            document.getElementById('adminLoginForm').style.display='none';
            document.getElementById('InitDBButton').style.display='block';
            document.getElementById('DeleteDBButton').style.display='block';
            document.getElementById('adminSection').style.display='block';
            fetchAndDisplayUsers();
            fetchAndDisplayStatistics();
        } else {
            document.getElementById('errorMessage').style.display = 'block';
        }
    });
    function fetchAndDisplayUsers() {
        console.log("Attempting to fetch users...");
        fetch('getAllUsers')
            .then(response => {
                if (!response.ok) {
                    throw new Error('Network response was not ok ' + response.statusText);
                }
                return response.json();
            })
            .then(users => {
                console.log("Fetched users: ", users);
                const usersList = document.getElementById('usersList');
                usersList.innerHTML = '';
                users.forEach(user => {
                    usersList.innerHTML += `<div>User: ${user.username}, Name: ${user.firstname} ${user.lastname}</div>`
                    + `<button onclick="deleteUser('${user.username}')">Delete user</button>`;
                });
            })
            .catch(error => {
                console.error('Error fetching users:', error);
                document.getElementById('usersList').innerHTML = 'Failed to load users.';
            });
    }
});

function fetchAndDisplayUsers() {
    fetch('getAllUsers')
        .then(response => {
            if (!response.ok) {
                throw new Error('Network response was not ok ' + response.statusText);
            }
            return response.json();
        })
        .then(users => {
            console.log("Fetched users: ", users);
            const usersList = document.getElementById('usersList');
            usersList.innerHTML = '';
            users.forEach(user => {
                usersList.innerHTML += `<div>User: ${user.username}, Name: ${user.firstname} ${user.lastname}</div>`
                    + `<button onclick="deleteUser('${user.username}')">Delete user</button>`;
            });
        })
        .catch(error => {
            console.error('Error fetching users:', error);
            document.getElementById('usersList').innerHTML = 'Failed to load users.';
        });
}

function deleteUser(username) {
    if(confirm("Are you sure you want to delete user with username " + username + "?")) {
        var xhr = new XMLHttpRequest();
        xhr.onload = function () {
            if (xhr.readyState === 4 && xhr.status === 200) {
                alert("Successfully deleted user!");
                fetchAndDisplayUsers();
                fetchAndDisplayStatistics();
            } else if (xhr.status !== 200) {
                alert("Failed to delete user.");
            }
        };
        xhr.open('DELETE', '/ServletWithDatabaseConnection2023_2024_Maven_war_exploded/deleteUser?username=' + encodeURIComponent(username));
        xhr.send();
    }
}
google.charts.load('current', {'packages':['corechart']});

function fetchAndDisplayStatistics() {
    fetch('statisticsServlet')
        .then(response => response.json())
        .then(statistics => {
            displayPieChart(statistics.numCats, statistics.numDogs);
            displayEarningsChart(statistics.moneyEarnedByKeepers, statistics.moneyEarnedByApp);
            displayBarChart(statistics.numPetKeepers, statistics.numPetOwners);
        })
        .catch(error => console.error('Error fetching statistics:', error));
    document.getElementById('piechart').style.display='block';
    document.getElementById('earningsChart').style.display='block';
    document.getElementById('barchart').style.display='block';
}

function displayPieChart(numCats, numDogs) {
    google.charts.setOnLoadCallback(function() {
        var data = google.visualization.arrayToDataTable([
            ['Pet Type', 'Number'],
            ['Cats', numCats],
            ['Dogs', numDogs]
        ]);
        var options = {title: 'Number of Cats and Dogs'};
        var chart = new google.visualization.PieChart(document.getElementById('piechart'));
        chart.draw(data, options);
    });
}
function displayEarningsChart(keepersEarnings, appEarnings) {
    google.charts.setOnLoadCallback(function() {
        var data = google.visualization.arrayToDataTable([
            ['Entity', 'Earnings'],
            ['Keepers', keepersEarnings],
            ['Application', appEarnings]
        ]);
        var options = {title: 'Earnings Distribution'};
        var chart = new google.visualization.BarChart(document.getElementById('earningsChart'));
        chart.draw(data, options);
    });
}
function displayBarChart(numKeepers, numOwners) {
    google.charts.setOnLoadCallback(function() {
        var data = google.visualization.arrayToDataTable([
            ['Category', 'Number'],
            ['Pet Keepers', numKeepers],
            ['Pet Owners', numOwners]
        ]);
        var options = {title: 'Number of Pet Keepers and Owners'};
        var chart = new google.visualization.BarChart(document.getElementById('barchart'));
        chart.draw(data, options);
    });
}